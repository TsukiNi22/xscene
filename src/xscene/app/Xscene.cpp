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
##  @file Xscene.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Arguments
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/startup/WindowsStartup.hpp"
#include "xscene/platform/SystemProcesses.hpp"
#include "xscene/platform/KeyboardAdapter.hpp"
#include "xscene/platform/SystemLauncher.hpp"
#include "xscene/platform/DesktopAdapter.hpp"
#include "xscene/platform/CaptureAdapter.hpp"
#include "xscene/core/startup/XdgStartup.hpp"
#include "xscene/core/macro/Recorder.hpp"
#include "xscene/platform/line_state.hpp"
#include "xscene/core/scene/folders.hpp"
#include "xscene/core/system/errors.hpp"
#include "xscene/ui/tty/record.hpp"
#include "xscene/app/Xscene.hpp"
#include "xscene/ui/cli/Cli.hpp"
#include "xscene/ui/tty/Tty.hpp"
#ifdef XSCENE_GUI
    #include "xscene/ui/gui/run.hpp"
#endif
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/service/InstanceLock.hpp>
#include <x/app/service/Autostart.hpp>
#include <x/term/tui/theme/Theme.hpp>
#include <x/app/cli/completion.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/app/environment.hpp>
#include <x/desktop/session.hpp>
#include <x/term/pty/Pty.hpp>
#include <system_error>
#include <algorithm>
#include <iostream>
#include <optional>
#include <cstdlib>
#include <thread>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

void xscene::Xscene::init(const int argc, const char* const argv[])
{
    xscene::ui::cli::setup_parser(this->_parser);
    this->_request = xscene::ui::cli::parse_request(this->_parser, argc, argv);
}

void xscene::Xscene::run(void)
{
    // Nothing of the computer is needed for these
    if (this->_request.common.version) {
        std::cout << "xscene " XSCENE_VERSION << std::endl;
        return;
    }
    if (!this->_request.common.completion.empty()) {
        const std::optional<x::app::Shell> shell = x::app::shell_named(this->_request.common.completion);
        if (!shell.has_value()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown shell (bash, zsh, fish): " + this->_request.common.completion);
        std::cout << x::app::completion_script(*shell, this->_parser, xscene::ui::cli::completion());
        return;
    }

    const x::app::Paths paths("xscene");
    const x::desktop::Session session = x::desktop::current_session();
    xscene::platform::SystemLauncher launcher;
    xscene::platform::DesktopAdapter desktop;
    xscene::platform::KeyboardAdapter keyboard;
    xscene::platform::SystemProcesses processes;
    #ifdef _WIN32
        xscene::startup::WindowsStartup startup(launcher, xscene::startup::windows_folders(x::app::process_environment(), paths.state()));
    #else
        xscene::startup::XdgStartup startup(xscene::startup::xdg_folders(x::app::process_environment(), x::app::home_folder(), paths.state()));
    #endif
    xscene::manage::Manager manager(
        {launcher, desktop, keyboard, processes, startup, x::app::process_environment(), [](const std::chrono::milliseconds time) {std::this_thread::sleep_for(time);}},
        {paths.config(), paths.state(), x::app::home_folder(), x::term::default_shell(), session.compositor, session.display == x::desktop::DisplayServer::Windows}
    );
    this->dispatch_(manager, paths.runtime());
}

void xscene::Xscene::dispatch_(xscene::manage::Manager& manager, const std::filesystem::path& runtime)
{
    if (this->_request.common.doctor) return this->doctor_(manager);
    if (this->_request.command.empty() && this->_request.common.interface == x::app::Interface::Gui) return this->window_(manager, runtime / "gui.lock");
    if (this->_request.command.empty()) return this->interface_(manager);
    if (this->_request.command == "record") return this->record_(manager);
    if (this->_request.command == "watch") return this->watch_(manager, runtime / "watch.lock");
    if (this->_request.command == "auto") return this->auto_(manager);
    if (this->_request.command == "login" && !this->_request.targets.empty() && this->_request.targets.front() != "cancel") return this->login_(manager);
    if (this->_request.command == "login" && this->_request.targets.empty() && this->_request.common.interface == x::app::Interface::Gui) return this->countdown_(manager);

    xscene::ui::cli::Cli cli(manager, {std::cin, std::cout, std::cerr, x::term::is_terminal()});
    this->_exit = cli.run(this->_request);
}

void xscene::Xscene::record_(xscene::manage::Manager& manager)
{
    const std::string& target = this->_request.targets.front();

    if (this->_request.global) return this->record_window_(manager);
    if (!x::term::is_terminal()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "record needs a terminal");
    if (std::getenv("XSCENE_RECORDING") != nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "this terminal is being recorded already (Ctrl+] stops it)");

    // Everything wrong is said before anything is typed
    const std::string after = manager.macroAfter(target, this->_request.after, false);
    const std::string name = manager.macroName(target, this->_request.name);
    const xscene::scene::Scene scene = manager.scene(target);
    x::term::PtyOptions shell;
    shell.folder = manager.options().home;
    for (std::size_t i = 0; i < scene.terminals.size(); ++i)
        if (after == "terminal:" + std::to_string(i + 1)) shell.folder = xscene::scene::resolve_folder(scene.terminals[i].main.pane.cwd, manager.options().home);

    xscene::macro::Recorder recorder(target + "." + name);
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    x::term::Pty pty;
    xscene::ui::tty::record_terminal(*terminal, pty, recorder, shell, [&pty](void) {return xscene::platform::line_state(pty);});

    xscene::ui::cli::Cli cli(manager, {std::cin, std::cout, std::cerr, true});
    this->_exit = cli.keep(target, {name, after, recorder.finish()});
}

void xscene::Xscene::record_window_(_unused xscene::manage::Manager& manager)
{
    #ifdef XSCENE_GUI
        const std::string& target = this->_request.targets.front();
        const std::string after = manager.macroAfter(target, this->_request.after, true);
        const std::string name = manager.macroName(target, this->_request.name);
        xscene::platform::CaptureAdapter capture;
        xscene::platform::DesktopAdapter desktop;
        this->_exit = xscene::ui::gui::run_record(manager, capture, desktop, target, name, after);
    #else
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "record --global needs the window: this xscene was built without it (XSCENE_GUI)");
    #endif
}

void xscene::Xscene::watch_(xscene::manage::Manager& manager, const std::filesystem::path& lock)
{
    std::error_code ignored;
    (void)std::filesystem::create_directories(lock.parent_path(), ignored);
    x::app::InstanceLock instance(lock);
    if (!instance.tryLock()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "another xscene watches already");

    // No end: the process is stopped by the session or the user
    while (true) {
        int interval = 1;
        try {
            interval = std::max(manager.settings().snapshotInterval, 1);
            (void)manager.saveSession();
        } catch (const utils::exception::IException& e) {
            std::cerr << xscene::system::error_text(e) << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::minutes(interval));
    }
}

void xscene::Xscene::auto_(const xscene::manage::Manager& manager)
{
    const std::string& wanted = this->_request.targets.front();

    if (wanted != "on" && wanted != "off") throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xscene auto <on|off>");
    #ifdef XSCENE_GUI
        const std::vector<std::string> command = {"xscene", "--gui", "--background"};
    #else
        const std::vector<std::string> command = {"xscene", "watch"};
    #endif
    const x::app::Autostart autostart("xscene");

    manager.setAutoSnapshot(wanted == "on");
    if (wanted == "on") autostart.enable(command, "Saves what is open, to offer it after a restart");
    else autostart.disable();
    std::cout << "automatic snapshot " << wanted << std::endl;
}

void xscene::Xscene::login_(const xscene::manage::Manager& manager)
{
    const std::string& wanted = this->_request.targets.front();

    if (wanted != "on" && wanted != "off") throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xscene login [on|off|cancel]");
    #ifdef XSCENE_GUI
        const std::vector<std::string> command = {"xscene", "--gui", "login"};
    #else
        const std::vector<std::string> command = {"xscene", "login"};
    #endif
    const x::app::Autostart autostart("xscene-login");

    if (wanted == "on") autostart.enable(command, "Closes the applications of login.close, after a delay to cancel");
    else autostart.disable();
    std::cout << "login rules " << wanted << std::endl;
    if (wanted == "on" && manager.settings().loginClose.empty()) std::cout << "no application in login.close of the settings yet" << std::endl;
}

void xscene::Xscene::countdown_(_unused xscene::manage::Manager& manager)
{
    #ifdef XSCENE_GUI
        this->_exit = xscene::ui::gui::run_login(manager);
    #else
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "this xscene was built without the window (XSCENE_GUI)");
    #endif
}

void xscene::Xscene::doctor_(const xscene::manage::Manager& manager)
{
    x::app::Doctor doctor;

    manager.addChecks(doctor);
    const std::vector<x::app::Finding> findings = doctor.run();
    if (this->_request.common.json) std::cout << x::app::report_json(findings).dump(2) << std::endl;
    else std::cout << x::app::report_text(findings);
    if (!x::app::healthy(findings)) this->_exit = KO;
}

void xscene::Xscene::window_(_unused xscene::manage::Manager& manager, _unused const std::filesystem::path& lock)
{
    #ifdef XSCENE_GUI
        this->_exit = xscene::ui::gui::run_window(manager, lock, this->_request.background);
    #else
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "this xscene was built without the window (XSCENE_GUI)");
    #endif
}

void xscene::Xscene::interface_(xscene::manage::Manager& manager)
{
    // Without a terminal there is nothing to draw: the help says what can be typed
    if (!x::term::is_terminal()) {
        this->_parser.help();
        return;
    }

    const x::term::Capabilities capabilities = x::term::detect_capabilities("XSCENE_TTY");
    const x::term::Theme theme = manager.settings().theme == "light" ? x::term::light_theme() : x::term::dark_theme();
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    xscene::ui::tty::Tty tty(manager, x::term::fit_theme(theme, capabilities), x::design::resolve_language("auto"));
    tty.run(*terminal, capabilities);
}
