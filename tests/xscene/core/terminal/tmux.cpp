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
#include <utils/utils.hpp>
#include "xscene/core/terminal/tmux.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

// A tmux which gives a new pane id to every creation, and fails on `failing`
static void play_tmux(xscene::testing::FakeLauncher& launcher, int& panes, const std::string failing = "")
{
    launcher.onRun = [&panes, failing](const xscene::system::Launch& launch) {
        const std::string& action = launch.argv.at(1);
        if (action == failing) return xscene::system::RunResult{1, "no space for new pane"};
        if (action == "new-session" || action == "new-window" || action == "split-window")
            return xscene::system::RunResult{0, "%" + std::to_string(panes++) + "\n"};
        return xscene::system::RunResult{0, ""};
    };
}

static std::vector<std::string> actions(const xscene::testing::FakeLauncher& launcher)
{
    std::vector<std::string> list;

    for (const xscene::system::Launch& launch: launcher.ran)
        list.push_back(launch.argv.at(1));
    return list;
}

static xscene::scene::Terminal layout(void)
{
    xscene::scene::Terminal terminal;

    terminal.main.pane = {"/w", {"make"}};
    terminal.main.splits.push_back({xscene::scene::SplitDirection::Down, {"src", {}}});
    terminal.tabs.push_back({"logs", {"", {"tail log"}}, {}});
    return terminal;
}

TEST(Tmux, TheSessionNameHasNoTargetSeparator)
{
    EXPECT_EQ(xscene::terminal::session_name("my.web: app", 0), "xscene-my-web--app-1");
}

TEST(Tmux, TabsSplitsAndLinesAreCreatedInOrder)
{
    xscene::testing::FakeLauncher launcher;
    int panes = 0;

    play_tmux(launcher, panes);
    xscene::terminal::create_session(launcher, "s", layout(), "/home/nobody");
    EXPECT_EQ(actions(launcher), (std::vector<std::string>{
        "new-session", "send-keys", "send-keys", "split-window", "new-window", "send-keys", "send-keys", "select-window", "select-pane",
    }));
    // The line is typed literally, in the pane it belongs to
    EXPECT_EQ(launcher.ran[1].argv, (std::vector<std::string>{"tmux", "send-keys", "-t", "%0", "-l", "--", "make"}));
    EXPECT_EQ(launcher.ran[3].argv, (std::vector<std::string>{"tmux", "split-window", "-t", "%0", "-v", "-c", xscene::testing::native("/w/src"), "-P", "-F", "#{pane_id}"}));
}

TEST(Tmux, AHalfMadeSessionIsRemoved)
{
    xscene::testing::FakeLauncher launcher;
    int panes = 0;

    play_tmux(launcher, panes, "split-window");
    EXPECT_THROW(xscene::terminal::create_session(launcher, "s", layout(), "/home/nobody"), utils::exception::IException);
    EXPECT_EQ(actions(launcher).back(), "kill-session");
}

TEST(Tmux, ExistsAndAttached)
{
    xscene::testing::FakeLauncher launcher;

    launcher.onRun = [](const xscene::system::Launch& launch) {
        if (launch.argv.at(1) == "has-session") return xscene::system::RunResult{1, ""};
        return xscene::system::RunResult{0, "/dev/pts/3: s\n"};
    };
    EXPECT_FALSE(xscene::terminal::session_exists(launcher, "s"));
    EXPECT_TRUE(xscene::terminal::session_attached(launcher, "s"));
    EXPECT_EQ(launcher.ran.front().argv.back(), "=s"); // this session only, not one starting like it
}

TEST(Tmux, ALineEndingWithASemicolonKeepsIt)
{
    xscene::testing::FakeLauncher launcher;
    xscene::scene::Terminal terminal;
    int panes = 0;

    terminal.main.pane = {"/w", {"make;", "find . -exec rm {} \\;", ";", "a; b"}};
    play_tmux(launcher, panes);
    xscene::terminal::create_session(launcher, "s", terminal, "/home/nobody");
    // tmux takes the '\' added away, and no other
    EXPECT_EQ(launcher.ran.at(1).argv.back(), "make\\;");
    EXPECT_EQ(launcher.ran.at(3).argv.back(), "find . -exec rm {} \\\\;");
    EXPECT_EQ(launcher.ran.at(5).argv.back(), "\\;");
    EXPECT_EQ(launcher.ran.at(7).argv.back(), "a; b");
}

TEST(Tmux, ALineTheTerminalWouldCutIsRefused)
{
    xscene::testing::FakeLauncher launcher;
    xscene::scene::Terminal terminal;
    int panes = 0;

    terminal.main.pane = {"/w", {std::string(4095, 'x')}};
    play_tmux(launcher, panes);
    xscene::terminal::create_session(launcher, "s", terminal, "/home/nobody");
    EXPECT_EQ(launcher.ran.at(1).argv.back(), std::string(4095, 'x'));

    terminal.main.pane = {"/w", {std::string(4096, 'x')}};
    launcher.ran.clear();
    EXPECT_THROW(xscene::terminal::create_session(launcher, "s", terminal, "/home/nobody"), utils::exception::IException);
    EXPECT_EQ(actions(launcher), (std::vector<std::string>{"new-session", "kill-session"}));
}
