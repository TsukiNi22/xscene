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
##  @file tmux.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/terminal/tmux.hpp"
#include "xscene/core/scene/folders.hpp"
#include <string_view>
#include <filesystem>
#include <cstddef>
#include <string>
#include <vector>

static constexpr std::size_t LINE_LIMIT = 4095; // bytes a terminal keeps of a line nobody reads yet

std::string xscene::terminal::session_name(std::string_view scene, const std::size_t index)
{
    std::string name = "xscene-";

    // tmux reads '.' and ':' as the separators of a target
    for (const char c: scene)
        name += (c == '.' || c == ':' || c == ' ') ? '-' : c;
    return name + "-" + std::to_string(index + 1);
}

// Run tmux and give what it wrote, throw when it fails
static std::string tmux(xscene::system::ILauncher& launcher, std::vector<std::string> arguments)
{
    // tmux reads an argument ending with ';' as the end of a command, and "\;" there as ';' itself
    for (std::string& argument: arguments)
        if (argument.ends_with(';')) argument.insert(argument.size() - 1, 1, '\\');
    arguments.insert(arguments.begin(), "tmux");
    const xscene::system::RunResult result = launcher.run({arguments, "", {}});

    if (!result.ok()) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "tmux " + arguments[1] + ": " + result.output);
    std::string output = result.output;
    while (output.ends_with('\n'))
        output.pop_back();
    return output;
}

bool xscene::terminal::session_exists(xscene::system::ILauncher& launcher, const std::string& session)
{
    return launcher.run({{"tmux", "has-session", "-t", "=" + session}, "", {}}).ok();
}

bool xscene::terminal::session_attached(xscene::system::ILauncher& launcher, const std::string& session)
{
    const xscene::system::RunResult result = launcher.run({{"tmux", "list-clients", "-t", "=" + session}, "", {}});
    return result.ok() && !result.output.empty();
}

std::vector<std::string> xscene::terminal::attach_command(const std::string& session)
{
    return {"tmux", "attach-session", "-t", "=" + session};
}

// Type each line in the shell of the pane
static void type_lines(xscene::system::ILauncher& launcher, const std::string& pane, const std::vector<std::string>& lines)
{
    for (const std::string& line: lines) {
        // A shell still starting leaves the line to the terminal, which cuts a longer one without a word
        if (line.size() > LINE_LIMIT)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
                "a command of " + std::to_string(line.size()) + " bytes would be cut by the terminal (" + std::to_string(LINE_LIMIT) + " at most): put it in a script");
        (void)tmux(launcher, {"send-keys", "-t", pane, "-l", "--", line});
        (void)tmux(launcher, {"send-keys", "-t", pane, "Enter"});
    }
}

// Commands and splits of a tab whose first pane already exists
static void fill_tab(xscene::system::ILauncher& launcher, const xscene::scene::Tab& tab, const std::string& first, const std::filesystem::path& folder)
{
    std::string pane = first;

    type_lines(launcher, first, tab.pane.run);
    for (const xscene::scene::SplitPane& split: tab.splits) {
        const std::string direction = split.direction == xscene::scene::SplitDirection::Right ? "-h" : "-v";
        const std::filesystem::path cwd = xscene::scene::resolve_folder(split.pane.cwd, folder);
        pane = tmux(launcher, {"split-window", "-t", pane, direction, "-c", cwd.string(), "-P", "-F", "#{pane_id}"});
        type_lines(launcher, pane, split.pane.run);
    }
}

void xscene::terminal::create_session(xscene::system::ILauncher& launcher, const std::string& session, const xscene::scene::Terminal& terminal, const std::filesystem::path& home)
{
    const std::filesystem::path folder = xscene::scene::resolve_folder(terminal.main.pane.cwd, home);
    std::vector<std::string> arguments = {"new-session", "-d", "-s", session, "-c", folder.string(), "-P", "-F", "#{pane_id}"};

    if (!terminal.main.title.empty()) arguments.insert(arguments.end(), {"-n", terminal.main.title});
    const std::string first = tmux(launcher, arguments);

    try {
        fill_tab(launcher, terminal.main, first, folder);
        for (const xscene::scene::Tab& tab: terminal.tabs) {
            const std::filesystem::path cwd = xscene::scene::resolve_folder(tab.pane.cwd, folder);
            std::vector<std::string> window = {"new-window", "-t", "=" + session + ":", "-c", cwd.string(), "-P", "-F", "#{pane_id}"};
            if (!tab.title.empty()) window.insert(window.end(), {"-n", tab.title});
            fill_tab(launcher, tab, tmux(launcher, window), cwd);
        }
        // Back on the first pane of the first tab
        (void)tmux(launcher, {"select-window", "-t", first});
        (void)tmux(launcher, {"select-pane", "-t", first});
    } catch (const utils::exception::IException&) {
        (void)launcher.run({{"tmux", "kill-session", "-t", "=" + session}, "", {}});
        throw;
    }
}
