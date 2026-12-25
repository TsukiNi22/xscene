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
##  @file Snapshot.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/terminal/drivers.hpp"
#include "xscene/core/apply/Protected.hpp"
#include "xscene/core/apply/Snapshot.hpp"
#include "xscene/core/app/matcher.hpp"
#include <x/app/text.hpp>
#include <string_view>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>
#include <array>
#include <map>

/* Programs a terminal pane runs to read what is typed */
static constexpr std::array<std::string_view, 11> SHELL_PROGRAMS = {
    "bash", "zsh", "fish", "sh", "dash", "ksh", "tcsh", "nu", "pwsh", "powershell.exe", "cmd.exe"
};

using Children = std::map<long long, std::vector<const xscene::system::Process*>>;

static bool is_shell(const xscene::system::Process& process)
{
    return std::ranges::find(SHELL_PROGRAMS, process.name) != SHELL_PROGRAMS.end();
}

// "tmux attach -t demo", "tmux new-session -A -s demo"; "" when the process is no client naming its session
static std::string named_session(const xscene::system::Process& process)
{
    if (!process.name.starts_with("tmux")) return "";
    for (std::size_t i = 1; i + 1 < process.command.size(); ++i) {
        if (process.command[i] != "-t" && process.command[i] != "-s") continue;
        const std::string& target = process.command[i + 1];
        return target.starts_with('=') ? target.substr(1) : target; // "=name": this session and no other
    }
    return "";
}

// First shells found under a process: the ones of the panes, not the ones they started. A tmux client
// started by the terminal itself has no shell above it and counts as one
static void top_shells(const Children& children, const long long pid, std::vector<const xscene::system::Process*>& shells, const int depth)
{
    const auto it = children.find(pid);

    if (it == children.end() || depth > 8) return;
    for (const xscene::system::Process* child: it->second) {
        if (is_shell(*child) || !named_session(*child).empty()) shells.push_back(child);
        else top_shells(children, child->pid, shells, depth + 1);
    }
}

// The session of the client found under a process
static std::string tmux_session(const Children& children, const long long pid, const int depth)
{
    const auto it = children.find(pid);

    if (it == children.end() || depth > 8) return "";
    for (const xscene::system::Process* child: it->second) {
        std::string session = named_session(*child);
        if (session.empty()) session = tmux_session(children, child->pid, depth + 1);
        if (!session.empty()) return session;
    }
    return "";
}

// "~/x" for what is in the home folder, so that the scene works for another user
static std::string short_folder(const std::filesystem::path& folder, const std::filesystem::path& home)
{
    const std::string path = folder.string();
    const std::string root = home.string();

    if (root.empty() || !path.starts_with(root)) return path;
    if (path.size() == root.size()) return "~";
    return path[root.size()] == '/' || path[root.size()] == '\\' ? "~" + path.substr(root.size()) : path;
}

static xscene::scene::Placement placement(const xscene::system::Window& window)
{
    xscene::scene::Placement place;

    if (window.workspace > 0) place.workspace = window.workspace;
    if (window.frame.width > 0 && window.frame.height > 0) place.frame = window.frame;
    return place;
}

static const xscene::terminal::Driver* terminal_of(const xscene::system::Window& window)
{
    for (const xscene::terminal::Driver& driver: xscene::terminal::drivers())
        if (xscene::app::same_app(window.app, {std::string(driver.app), std::string(driver.name)})) return &driver;
    return nullptr;
}

// Files and URLs given on the command line of an application; its flags and its program are left out
static void add_items(xscene::scene::App& app, const xscene::system::Process& process, const std::filesystem::path& home)
{
    for (std::size_t i = 1; i < process.command.size(); ++i) {
        const std::string& argument = process.command[i];
        std::error_code error;

        if (argument.starts_with("-")) continue;
        if (argument.starts_with("http://") || argument.starts_with("https://")) {
            app.urls.push_back(argument);
        } else if (std::filesystem::path(argument).is_absolute() && std::filesystem::exists(argument, error) && !argument.starts_with("/usr/")) {
            app.files.push_back(short_folder(argument, home));
        }
    }
}

xscene::scene::Scene xscene::apply::take_snapshot(const xscene::apply::SnapshotContext& context, const std::string& name)
{
    if (!context.desktop.available())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the windows of this desktop cannot be listed: " + context.desktop.error());

    const std::vector<xscene::system::Process> processes = context.processes.list();
    const long long self = context.processes.self();
    std::map<long long, const xscene::system::Process*> byPid;
    std::map<long long, std::size_t> used; // windows already seen of a process
    Children children;
    xscene::scene::Scene scene;

    for (const xscene::system::Process& process: processes) {
        byPid[process.pid] = &process;
        children[process.parent].push_back(&process);
    }
    for (auto& [_, list]: children)
        std::ranges::sort(list, {}, &xscene::system::Process::pid);
    scene.name = name;
    for (const xscene::system::Window& window: context.desktop.list()) {
        if ((window.pid != 0 && window.pid == self) || xscene::apply::is_desktop_shell(window.app) || xscene::app::same_app(window.app, {"xscene"})) continue;

        const std::size_t index = window.pid == 0 ? 0 : used[window.pid]++;
        const xscene::terminal::Driver* driver = terminal_of(window);
        if (driver != nullptr) {
            xscene::scene::Terminal terminal;
            std::vector<const xscene::system::Process*> shells;
            terminal.app = driver->name;
            terminal.place = placement(window);
            if (window.pid != 0) top_shells(children, window.pid, shells, 0);
            // A terminal of one process: its shells are taken in the order of its windows
            if (!shells.empty()) {
                const xscene::system::Process& shell = *shells[std::min(index, shells.size() - 1)];
                terminal.main.pane.cwd = short_folder(shell.cwd, context.home);
                terminal.tmux = named_session(shell);
                if (terminal.tmux.empty()) terminal.tmux = tmux_session(children, shell.pid, 0);
            }
            scene.terminals.push_back(std::move(terminal));
            continue;
        }

        const auto found = byPid.find(window.pid);
        const std::optional<xscene::app::DesktopEntry> entry = context.catalog.findWindow(window.app);
        xscene::scene::App app;
        if (entry.has_value()) app.id = entry->id;
        else if (found != byPid.end() && !found->second->command.empty()) app.id = std::filesystem::path(found->second->command.front()).filename().string();
        else app.id = window.app;
        if (app.id.empty()) continue;
        app.place = placement(window);
        if (found != byPid.end() && index == 0) add_items(app, *found->second, context.home);
        scene.apps.push_back(std::move(app));
    }
    return scene;
}
