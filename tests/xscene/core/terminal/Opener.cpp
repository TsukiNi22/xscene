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

#include "xscene/core/terminal/Opener.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>

static const xscene::terminal::OpenerOptions OPTIONS = {{}, "/bin/sh", "/home/nobody", x::desktop::Compositor::Unknown, false};

static xscene::scene::Scene with(const xscene::scene::Terminal& terminal)
{
    xscene::scene::Scene scene;

    scene.name = "work";
    scene.terminals.push_back(terminal);
    return scene;
}

static xscene::scene::Terminal tabbed(void)
{
    xscene::scene::Terminal terminal;

    terminal.app = "kitty";
    terminal.tabs.push_back({"logs", {"/var/log", {"ls"}}, {{xscene::scene::SplitDirection::Right, {}}}});
    return terminal;
}

static bool noted(const xscene::terminal::TerminalPlan& plan, const std::string& part)
{
    return std::ranges::any_of(plan.notes, [&part](const std::string& note) {return note.find(part) != std::string::npos;});
}

/* Plan */
TEST(Opener, TheTerminalOfTheSceneIsNotReplaced)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, OPTIONS);
    xscene::scene::Terminal terminal;

    launcher.programs = {"foot"};
    terminal.app = "kitty";
    EXPECT_NE(opener.plan(with(terminal), 0).error.find("not installed"), std::string::npos);
    terminal.app = "nothing";
    EXPECT_NE(opener.plan(with(terminal), 0).error.find("unknown"), std::string::npos);
}

TEST(Opener, ALayoutGoesInATmuxSession)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, OPTIONS);

    launcher.programs = {"kitty", "tmux"};
    const xscene::terminal::TerminalPlan plan = opener.plan(with(tabbed()), 0);
    EXPECT_TRUE(plan.error.empty());
    EXPECT_EQ(plan.session, "xscene-work-1");
    ASSERT_EQ(plan.windows.size(), 1U);
    EXPECT_EQ(plan.windows[0].app, "kitty");
    EXPECT_EQ(plan.windows[0].launch.argv.back(), "=xscene-work-1");
}

TEST(Opener, WithoutTmuxOneWindowPerTabAndItIsSaid)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, OPTIONS);

    launcher.programs = {"kitty"};
    const xscene::terminal::TerminalPlan plan = opener.plan(with(tabbed()), 0);
    EXPECT_TRUE(plan.session.empty());
    EXPECT_EQ(plan.windows.size(), 2U);
    EXPECT_TRUE(noted(plan, "splits"));
    EXPECT_TRUE(noted(plan, "one window per tab"));
}

TEST(Opener, WindowsTerminalMakesTheLayoutItself)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, {{}, "", "/home/nobody", x::desktop::Compositor::Unknown, true});
    xscene::scene::Terminal terminal = tabbed();

    launcher.programs = {"wt", "tmux"};
    terminal.app = "windows-terminal";
    terminal.main.pane.run = {"echo a; echo b"};
    const xscene::terminal::TerminalPlan plan = opener.plan(with(terminal), 0);
    ASSERT_EQ(plan.windows.size(), 1U);
    const std::vector<std::string>& argv = plan.windows[0].launch.argv;
    EXPECT_NE(std::ranges::find(argv, "split-pane"), argv.end());
    EXPECT_NE(std::ranges::find(argv, "echo a\\; echo b"), argv.end()); // ';' separates the actions of wt
}

/* Open */
TEST(Opener, ASessionAlreadyShownOpensNothing)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, OPTIONS);
    xscene::scene::Terminal terminal;

    launcher.programs = {"kitty", "tmux"};
    launcher.onRun = [](const xscene::system::Launch&) {return xscene::system::RunResult{0, "client"};};
    terminal.tmux = "dev";
    const xscene::terminal::TerminalPlan plan = opener.plan(with(terminal), 0);
    EXPECT_FALSE(opener.open(terminal, plan).opened);
    EXPECT_TRUE(launcher.started.empty());
}

TEST(Opener, ADetachedSessionIsResumedWithoutTypingAgain)
{
    xscene::testing::FakeLauncher launcher;
    xscene::terminal::Opener opener(launcher, OPTIONS);
    xscene::scene::Terminal terminal;

    launcher.programs = {"kitty", "tmux"};
    terminal.tmux = "dev";
    terminal.main.pane.run = {"make serve"};
    const xscene::terminal::OpenResult result = opener.open(terminal, opener.plan(with(terminal), 0));
    EXPECT_TRUE(result.opened);
    EXPECT_EQ(result.pids.size(), 1U);
    for (const xscene::system::Launch& launch: launcher.ran)
        EXPECT_NE(launch.argv.at(1), "send-keys");
}
