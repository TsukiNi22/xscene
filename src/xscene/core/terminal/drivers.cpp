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
##  @file drivers.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/terminal/drivers.hpp"
#include <string_view>
#include <string>
#include <vector>

const std::vector<xscene::terminal::Driver>& xscene::terminal::drivers(void)
{
    // name, program, app, head, folder, title, title prefix, command
    static const std::vector<xscene::terminal::Driver> list = {
        {"ptyxis", "ptyxis", "org.gnome.Ptyxis", {"--new-window"}, "-d", "-T", "", "--"},
        {"gnome-terminal", "gnome-terminal", "org.gnome.Terminal", {}, "--working-directory=", "--title=", "", "--"},
        {"konsole", "konsole", "org.kde.konsole", {}, "--workdir", "-p", "tabtitle=", "-e"},
        {"kitty", "kitty", "kitty", {}, "--directory", "--title", "", ""},
        {"wezterm", "wezterm", "org.wezfurlong.wezterm", {"start"}, "--cwd", "", "", "--"},
        {"foot", "foot", "foot", {}, "--working-directory=", "--title=", "", ""},
        {"alacritty", "alacritty", "Alacritty", {}, "--working-directory", "--title", "", "-e"},
        {"windows-terminal", "wt", "WindowsTerminal", {"-w", "new", "new-tab"}, "-d", "--title", "", ""},
        {"xterm", "xterm", "XTerm", {}, "", "-T", "", "-e"},
        {"cmd", "cmd", "cmd", {}, "", "", "", ""},
    };
    return list;
}

const xscene::terminal::Driver* xscene::terminal::find_driver(std::string_view name)
{
    for (const xscene::terminal::Driver& driver: xscene::terminal::drivers())
        if (driver.name == name) return &driver;
    return nullptr;
}

// A flag ending with '=' holds its value in the same argument
static void add_flag(std::vector<std::string>& argv, std::string_view flag, const std::string& value)
{
    if (flag.empty() || value.empty()) return;
    if (flag.ends_with('=')) {
        argv.push_back(std::string(flag) + value);
    } else {
        argv.emplace_back(flag);
        argv.push_back(value);
    }
}

std::vector<std::string> xscene::terminal::driver_argv(const xscene::terminal::Driver& driver, const std::string& folder, const std::string& title, const std::vector<std::string>& command)
{
    // The command of a cmd window is a cmd already
    if (driver.name == "cmd") return command.empty() ? std::vector<std::string>{"cmd"} : command;

    std::vector<std::string> argv = {std::string(driver.program)};
    for (std::string_view argument: driver.head)
        argv.emplace_back(argument);
    add_flag(argv, driver.folder, folder);
    if (!title.empty()) add_flag(argv, driver.title, std::string(driver.titlePrefix) + title);
    if (command.empty()) return argv;
    if (!driver.command.empty()) argv.emplace_back(driver.command);
    argv.insert(argv.end(), command.begin(), command.end());
    return argv;
}

// Single quotes of a POSIX shell, also read by fish
static std::string quote(const std::string& text)
{
    std::string quoted = "'";

    for (const char c: text) {
        if (c == '\'') quoted += "'\\''";
        else quoted += c;
    }
    return quoted + "'";
}

std::vector<std::string> xscene::terminal::pane_command(const std::string& shell, const std::vector<std::string>& run, const bool windows)
{
    std::string script;

    if (run.empty()) return {};
    if (windows) {
        for (const std::string& line: run)
            script += (script.empty() ? "" : " && ") + line;
        return {"cmd", "/K", script};
    }

    for (const std::string& line: run)
        script += line + "\n";
    // Interactive: the commands see the aliases and the PATH of the user
    return {shell, "-i", "-c", script + "exec " + quote(shell)};
}

const xscene::terminal::Driver* xscene::terminal::choose_driver(const std::vector<std::string>& wanted, const x::desktop::Compositor compositor, const xscene::system::ILauncher& launcher)
{
    std::vector<std::string> names = wanted;

    if (compositor == x::desktop::Compositor::Gnome) names.insert(names.end(), {"ptyxis", "gnome-terminal"});
    if (compositor == x::desktop::Compositor::Kde) names.push_back("konsole");
    if (compositor == x::desktop::Compositor::Hyprland || compositor == x::desktop::Compositor::Sway) names.insert(names.end(), {"kitty", "foot"});
    for (const xscene::terminal::Driver& driver: xscene::terminal::drivers())
        names.emplace_back(driver.name);

    for (const std::string& name: names) {
        const xscene::terminal::Driver* driver = xscene::terminal::find_driver(name);
        if (driver != nullptr && launcher.find(driver->program).has_value()) return driver;
    }
    return nullptr;
}
