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
##  @file Tty.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "fakes/ManagerBench.hpp"
#include "xscene/ui/tty/Tty.hpp"
#include <x/term/tui/theme/Theme.hpp>
#include <initializer_list>
#include <gtest/gtest.h>
#include <string_view>
#include <string>

static void press(xscene::ui::tty::Tty& tty, const std::initializer_list<std::string_view> keys)
{
    for (const std::string_view key: keys)
        tty.handle(*x::term::parse_key(key));
}

static std::string screen(xscene::ui::tty::Tty& tty)
{
    x::term::Grid grid(x::term::Size{100, 24});

    (void)tty.draw(grid);
    return grid.plain();
}

static bool shows(xscene::ui::tty::Tty& tty, const std::string& text)
{
    return screen(tty).find(text) != std::string::npos;
}

TEST(Tty, NoSceneSaysHowToMakeOne)
{
    xscene::testing::ManagerBench bench;
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());

    tty.refresh();
    EXPECT_TRUE(shows(tty, "none: press n"));
    press(tty, {"enter", "d"});
    EXPECT_FALSE(tty.done());
    press(tty, {"q"});
    EXPECT_TRUE(tty.done());
}

TEST(Tty, ANewSceneIsNamedThenEdited)
{
    xscene::testing::ManagerBench bench;
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());

    tty.refresh();
    press(tty, {"n", "w", "o", "r", "k", "enter"});
    EXPECT_TRUE(bench.manager.contains("work"));
    EXPECT_EQ(tty.editing(), "work");
}

TEST(Tty, AnApprovedSceneLoadsAtOnce)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    press(tty, {"enter"});
    tty.wait();
    EXPECT_EQ(bench.launcher.started.size(), 1U);
    EXPECT_TRUE(shows(tty, "work loaded"));
}

TEST(Tty, AChangedSceneIsAskedFirst)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work");
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    EXPECT_TRUE(shows(tty, "(changed)"));

    press(tty, {"enter", "n"});
    tty.wait();
    EXPECT_TRUE(bench.launcher.started.empty());

    press(tty, {"enter", "y"});
    tty.wait();
    EXPECT_EQ(bench.launcher.started.size(), 1U);
    EXPECT_TRUE(bench.manager.review("work").approved);
}

TEST(Tty, AnInvalidSceneStaysListed)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work", "nothing = \n");
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    EXPECT_TRUE(shows(tty, "(invalid)"));
    press(tty, {"enter"});
    EXPECT_TRUE(bench.launcher.started.empty());
}

TEST(Tty, ADeletionIsAskedFirst)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    press(tty, {"d", "n"});
    EXPECT_TRUE(bench.manager.contains("work"));
    press(tty, {"d", "y"});
    EXPECT_FALSE(bench.manager.contains("work"));
}

TEST(Tty, ASnapshotIsNamedAndReplacedOnlyOnYes)
{
    xscene::testing::ManagerBench bench;
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());

    bench.desktop.open("editor", 20);
    tty.refresh();
    press(tty, {"s", "n", "o", "w", "enter"});
    EXPECT_TRUE(bench.manager.contains("now"));
    EXPECT_TRUE(shows(tty, "now saved"));

    bench.write("now", "description = \"kept\"\n");
    press(tty, {"s", "n", "o", "w", "enter", "n"});
    EXPECT_EQ(bench.manager.scene("now").description, "kept");
    press(tty, {"s", "n", "o", "w", "enter", "y"});
    EXPECT_TRUE(bench.manager.scene("now").description.empty());
}

// A scene of one application which closes the others, a browser being open
static std::uint64_t closing_bench(xscene::testing::ManagerBench& bench)
{
    bench.approved("work", "close_others = true\n\n[[app]]\nid = \"editor\"\n");
    bench.processes.add(40, 1, "browser");
    return bench.desktop.open("browser", 40);
}

TEST(Tty, TheOtherApplicationsAreClosedOnlyOnYes)
{
    xscene::testing::ManagerBench bench;
    const std::uint64_t browser = closing_bench(bench);
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());

    tty.refresh();
    press(tty, {"enter"});
    EXPECT_TRUE(shows(tty, "Close the other applications?"));
    press(tty, {"n"});
    tty.wait();
    EXPECT_TRUE(bench.desktop.closed.empty());
    EXPECT_EQ(bench.launcher.started.size(), 1U);

    press(tty, {"enter", "y"});
    tty.wait();
    EXPECT_EQ(bench.desktop.closed, std::vector<std::uint64_t>{browser});
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Tty, ForcedOnlyAfterItsOwnQuestion)
{
    xscene::testing::ManagerBench bench;

    bench.desktop.kept.insert(closing_bench(bench));
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    press(tty, {"enter", "y"});
    tty.wait();
    EXPECT_TRUE(shows(tty, "f forces"));
    press(tty, {"f"});
    EXPECT_TRUE(shows(tty, "Force them?"));
    press(tty, {"n"});
    EXPECT_TRUE(bench.processes.killed.empty());
    press(tty, {"f", "y"});
    tty.wait();
    EXPECT_EQ(bench.processes.killed, std::vector<long long>{40});
}

TEST(Tty, WhatASceneOpenedIsClosedOnYes)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work");
    bench.opening();
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());
    tty.refresh();
    press(tty, {"enter"});
    tty.wait();
    press(tty, {"c", "n"});
    EXPECT_TRUE(bench.desktop.closed.empty());
    press(tty, {"c", "y"});
    tty.wait();
    EXPECT_TRUE(bench.desktop.windows.empty());
    press(tty, {"c"});
    EXPECT_TRUE(shows(tty, "nothing of work to close"));
}

TEST(Tty, TheSessionOfBeforeARestartIsOfferedOnce)
{
    xscene::testing::ManagerBench bench;
    xscene::ui::tty::Tty tty(bench.manager, x::term::dark_theme());

    (void)bench.desktop.open("editor", 20);
    (void)bench.manager.saveSession();
    bench.processes.booted = "second";
    bench.desktop.windows.clear();
    tty.refresh();
    tty.offerRestore();
    EXPECT_TRUE(shows(tty, "before the restart"));
    press(tty, {"n"});
    EXPECT_TRUE(bench.manager.sessionDismissed());
    tty.offerRestore();
    EXPECT_FALSE(shows(tty, "before the restart"));
    EXPECT_TRUE(bench.launcher.started.empty());
    EXPECT_TRUE(bench.manager.previousSession().has_value()); // still there for "xscene restore"
}
