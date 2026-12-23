/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Opener.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/terminal/drivers.hpp"
#include "xscene/core/terminal/Opener.hpp"
#include "xscene/core/scene/folders.hpp"
#include "xscene/core/terminal/tmux.hpp"
#include <filesystem>
#include <algorithm>
#include <utility>
#include <string>
#include <vector>

xscene::terminal::Opener::Opener(xscene::system::ILauncher& launcher, xscene::terminal::OpenerOptions options)
: _launcher{launcher}, _options{std::move(options)}
{
    /* Nothing */
}

// Without tmux nor native layout: one window per tab, the splits are lost
static std::vector<xscene::terminal::TerminalWindow> tab_windows(const xscene::terminal::Driver& driver, const xscene::scene::Terminal& terminal, const xscene::terminal::OpenerOptions& options)
{
    std::vector<const xscene::scene::Tab*> tabs = {&terminal.main};
    std::vector<xscene::terminal::TerminalWindow> windows;
    const std::filesystem::path base = xscene::scene::resolve_folder(terminal.main.pane.cwd, options.home);

    for (const xscene::scene::Tab& tab: terminal.tabs)
        tabs.push_back(&tab);
    for (const xscene::scene::Tab* tab: tabs) {
        const std::filesystem::path folder = tab == &terminal.main ? base : xscene::scene::resolve_folder(tab->pane.cwd, base);
        const std::vector<std::string> command = xscene::terminal::pane_command(options.shell, tab->pane.run, options.windows);
        windows.push_back({{xscene::terminal::driver_argv(driver, folder.string(), tab->title, command), folder.string(), {}}, std::string(driver.app), tab->title});
    }
    return windows;
}

// Add one pane to a command line of Windows Terminal, which reads ';' as its separator
static void add_pane(std::vector<std::string>& argv, const xscene::scene::Pane& pane, const std::filesystem::path& folder)
{
    argv.insert(argv.end(), {"-d", folder.string()});
    std::vector<std::string> command = xscene::terminal::pane_command("cmd", pane.run, true);

    for (std::string& argument: command) {
        for (std::size_t i = argument.find(';'); i != std::string::npos; i = argument.find(';', i + 2))
            argument.insert(i, 1, '\\');
        argv.push_back(argument);
    }
}

// Every tab and split in one window of Windows Terminal
static xscene::terminal::TerminalWindow native_window(const xscene::terminal::Driver& driver, const xscene::scene::Terminal& terminal, const xscene::terminal::OpenerOptions& options)
{
    const std::filesystem::path base = xscene::scene::resolve_folder(terminal.main.pane.cwd, options.home);
    std::vector<std::string> argv = {std::string(driver.program), "-w", "new"};
    std::vector<const xscene::scene::Tab*> tabs = {&terminal.main};

    for (const xscene::scene::Tab& tab: terminal.tabs)
        tabs.push_back(&tab);
    for (const xscene::scene::Tab* tab: tabs) {
        const std::filesystem::path folder = tab == &terminal.main ? base : xscene::scene::resolve_folder(tab->pane.cwd, base);
        if (tab != &terminal.main) argv.emplace_back(";");
        argv.emplace_back("new-tab");
        if (!tab->title.empty()) argv.insert(argv.end(), {"--title", tab->title});
        add_pane(argv, tab->pane, folder);
        for (const xscene::scene::SplitPane& split: tab->splits) {
            argv.insert(argv.end(), {";", "split-pane", split.direction == xscene::scene::SplitDirection::Right ? "-V" : "-H"});
            add_pane(argv, split.pane, xscene::scene::resolve_folder(split.pane.cwd, folder));
        }
    }
    return {{argv, base.string(), {}}, std::string(driver.app), terminal.main.title};
}

xscene::terminal::TerminalPlan xscene::terminal::Opener::plan(const xscene::scene::Scene& scene, const std::size_t index) const
{
    const xscene::scene::Terminal& terminal = scene.terminals.at(index);
    xscene::terminal::TerminalPlan plan;
    const xscene::terminal::Driver* driver = nullptr;

    // A terminal named by the scene is not replaced by another one
    if (!terminal.app.empty()) {
        driver = xscene::terminal::find_driver(terminal.app);
        if (driver == nullptr) plan.error = "unknown terminal '" + terminal.app + "'";
        else if (!this->_launcher.find(driver->program).has_value()) plan.error = terminal.app + " is not installed";
    } else {
        driver = xscene::terminal::choose_driver(this->_options.preferred, this->_options.compositor, this->_launcher);
        if (driver == nullptr) plan.error = "no known terminal is installed";
    }
    if (!plan.error.empty()) return plan;

    const bool wanted = !terminal.tmux.empty() || (terminal.hasLayout() && driver->name != "windows-terminal");
    if (wanted && this->_launcher.find("tmux").has_value()) {
        plan.session = terminal.tmux.empty() ? xscene::terminal::session_name(scene.name, index) : terminal.tmux;
        const std::filesystem::path folder = xscene::scene::resolve_folder(terminal.main.pane.cwd, this->_options.home);
        const std::vector<std::string> argv = xscene::terminal::driver_argv(*driver, folder.string(), terminal.main.title, xscene::terminal::attach_command(plan.session));
        plan.windows.push_back({{argv, folder.string(), {}}, std::string(driver->app), terminal.main.title});
        return plan;
    }

    if (!terminal.tmux.empty()) plan.notes.emplace_back("tmux is not installed: no session to resume");
    if (terminal.hasLayout() && driver->name == "windows-terminal") {
        plan.windows.push_back(native_window(*driver, terminal, this->_options));
        return plan;
    }
    const bool splits = !terminal.main.splits.empty() || std::ranges::any_of(terminal.tabs, [](const xscene::scene::Tab& tab) {return !tab.splits.empty();});
    if (splits) plan.notes.emplace_back("splits need tmux: not opened");
    if (!terminal.tabs.empty()) plan.notes.emplace_back("tabs need tmux: one window per tab");
    plan.windows = tab_windows(*driver, terminal, this->_options);
    return plan;
}

xscene::terminal::OpenResult xscene::terminal::Opener::open(const xscene::scene::Terminal& terminal, const xscene::terminal::TerminalPlan& plan)
{
    xscene::terminal::OpenResult result;

    if (!plan.error.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, plan.error);
    if (!plan.session.empty()) {
        // Resume: the session keeps what runs in it, nothing is typed again
        if (!xscene::terminal::session_exists(this->_launcher, plan.session))
            xscene::terminal::create_session(this->_launcher, plan.session, terminal, this->_options.home);
        else if (xscene::terminal::session_attached(this->_launcher, plan.session))
            return result;
    }
    for (const xscene::terminal::TerminalWindow& window: plan.windows)
        result.pids.push_back(this->_launcher.start(window.launch));
    result.opened = true;
    return result;
}
