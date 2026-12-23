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
##  @file Manager.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/manage/Manager.hpp"
#include "fakes/ManagerBench.hpp"
#include <gtest/gtest.h>
#include <fstream>
#include <string>

TEST(Manager, ACreatedSceneIsApproved)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    EXPECT_TRUE(bench.manager.contains("work"));
    EXPECT_TRUE(bench.manager.review("work").approved);
    EXPECT_THROW(bench.manager.create("work"), utils::exception::IException);
    EXPECT_THROW(bench.manager.create("../work"), utils::exception::IException);
}

TEST(Manager, ASceneIsNotRunBeforeItsApproval)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work");
    const xscene::manage::Review review = bench.manager.review("work");
    EXPECT_FALSE(review.approved);
    EXPECT_TRUE(review.changed);
    EXPECT_FALSE(review.lines.empty());
    EXPECT_THROW((void)bench.manager.load("work", false), utils::exception::IException);
    EXPECT_TRUE(bench.launcher.started.empty());

    bench.manager.approve(review);
    EXPECT_TRUE(bench.manager.load("work", false).ok());
    EXPECT_EQ(bench.launcher.started.size(), 1U);
}

TEST(Manager, ADryRunNeedsNoApproval)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work");
    EXPECT_EQ(bench.manager.load("work", true).items.size(), 1U);
    EXPECT_TRUE(bench.launcher.started.empty());
}

TEST(Manager, AFileFromElsewhereIsReviewedThenAdded)
{
    xscene::testing::ManagerBench bench;

    std::ofstream(bench.sandbox.path("shared.toml")) << "[[app]]\nid = \"editor\"\n";
    const xscene::manage::Review review = bench.manager.reviewFile(bench.sandbox.path("shared.toml"), "");
    EXPECT_EQ(review.name, "shared");
    EXPECT_FALSE(review.approved);
    EXPECT_FALSE(bench.manager.contains("shared"));

    bench.manager.add(review);
    EXPECT_TRUE(bench.manager.review("shared").approved);
    EXPECT_THROW((void)bench.manager.reviewFile(bench.sandbox.path("shared.toml"), ""), utils::exception::IException);
    EXPECT_THROW((void)bench.manager.reviewFile(bench.sandbox.path("missing.toml"), "other"), utils::exception::IException);
}

TEST(Manager, EditingKeepsTheApproval)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.launcher.onAttach = [&bench](const xscene::system::Launch&) {
        bench.write("work");
        return 0;
    };
    bench.manager.edit("work");
    ASSERT_EQ(bench.launcher.attached.size(), 1U);
    EXPECT_EQ(bench.launcher.attached[0].argv.front(), "ed");
    EXPECT_TRUE(bench.manager.review("work").approved);
}

TEST(Manager, AFailedEditorIsAnError)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.launcher.onAttach = [](const xscene::system::Launch&) {return 1;};
    EXPECT_THROW(bench.manager.edit("work"), utils::exception::IException);
}

TEST(Manager, RemovedWithItsApproval)
{
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.manager.remove("work");
    EXPECT_FALSE(bench.manager.contains("work"));
    EXPECT_THROW(bench.manager.remove("work"), utils::exception::IException);
}

TEST(Manager, ASnapshotIsSavedAndApproved)
{
    xscene::testing::ManagerBench bench;

    bench.desktop.open("editor", 20);
    EXPECT_FALSE(bench.manager.snapshot("now", false, true).apps.empty());
    EXPECT_FALSE(bench.manager.contains("now"));

    (void)bench.manager.snapshot("now", false, false);
    EXPECT_TRUE(bench.manager.review("now").approved);
    EXPECT_THROW((void)bench.manager.snapshot("now", false, false), utils::exception::IException);
    EXPECT_NO_THROW((void)bench.manager.snapshot("now", true, false));
    EXPECT_THROW((void)bench.manager.snapshot("../now", false, false), utils::exception::IException);
}

TEST(Manager, ASnapshotKeepsTheMacrosOfAnApprovedSceneOnly)
{
    xscene::testing::ManagerBench bench;
    const std::string content = "description = \"mine\"\n\n[[macro]]\nname = \"go\"\nkeys = [\"enter\"]\n";

    bench.desktop.open("editor", 20);
    bench.manager.create("work");
    bench.write("work", content);
    EXPECT_TRUE(bench.manager.snapshot("work", true, false).macros.empty());

    bench.write("work", content);
    bench.manager.approve(bench.manager.review("work"));
    const xscene::scene::Scene scene = bench.manager.snapshot("work", true, false);
    EXPECT_EQ(scene.description, "mine");
    EXPECT_EQ(scene.macros.size(), 1U);
}

TEST(Manager, WhatALoadOpenedIsRememberedUntilARestart)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work");
    bench.opening();
    (void)bench.desktop.open("browser", 50); // there before the load
    EXPECT_TRUE(bench.manager.load("work", false).ok());
    const xscene::apply::Record record = bench.manager.opened("work");
    ASSERT_EQ(record.targets.size(), 1U);
    EXPECT_NE(record.targets[0].pid, 50);

    bench.processes.booted = "second";
    EXPECT_TRUE(bench.manager.opened("work").targets.empty());
    EXPECT_TRUE(bench.manager.opened("unknown").targets.empty());
}

TEST(Manager, ASceneWhichClosesTheOthersSparesWhatItKeeps)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work", "close_others = true\nkeep = [\"music\"]\n\n[[app]]\nid = \"editor\"\n");
    bench.approved("calm");
    (void)bench.desktop.open("editor", 20);
    (void)bench.desktop.open("music", 30);
    (void)bench.desktop.open("browser", 40);
    (void)bench.desktop.open("gnome-shell", 5);

    const std::vector<xscene::apply::Target> others = bench.manager.others("work");
    ASSERT_EQ(others.size(), 1U);
    EXPECT_EQ(others[0].app, "browser");
    EXPECT_TRUE(bench.manager.others("calm").empty());
    EXPECT_TRUE(bench.desktop.closed.empty()); // listing closes nothing
}

TEST(Manager, TheTerminalShowingTmuxIsNeverClosed)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work", "close_others = true\n");
    bench.tmux = true;
    bench.launcher.programs.insert("tmux");
    bench.launcher.onRun = [](const xscene::system::Launch&) {return xscene::system::RunResult{0, "100\n"};};
    bench.processes.add(100, 1, "kitty");
    (void)bench.desktop.open("kitty", 100);
    EXPECT_TRUE(bench.manager.others("work").empty());
}

TEST(Manager, TheSessionIsOfferedAfterARestart)
{
    xscene::testing::ManagerBench bench;

    EXPECT_THROW((void)bench.manager.restore(false), utils::exception::IException);
    (void)bench.desktop.open("editor", 20);
    EXPECT_TRUE(bench.manager.saveSession());
    EXPECT_FALSE(bench.manager.previousSession().has_value());

    bench.processes.booted = "second";
    bench.desktop.windows.clear();
    EXPECT_FALSE(bench.manager.saveSession()); // nothing open: the one of before stays
    ASSERT_TRUE(bench.manager.previousSession().has_value());
    EXPECT_TRUE(bench.manager.restore(false).ok());
    EXPECT_EQ(bench.launcher.started.size(), 1U);

    bench.manager.forgetSession();
    EXPECT_FALSE(bench.manager.previousSession().has_value());
}

TEST(Manager, NothingIsSavedWithoutADesktop)
{
    xscene::testing::ManagerBench bench;

    bench.desktop.reachable = false;
    EXPECT_FALSE(bench.manager.saveSession());
    bench.manager.setAutoSnapshot(true);
    EXPECT_TRUE(bench.manager.settings().autoSnapshot);
}

TEST(Manager, TheLoginRulesNameWhatIsClosed)
{
    xscene::testing::ManagerBench bench;

    (void)bench.desktop.open("browser", 40);
    bench.processes.add(40, 1, "browser");
    EXPECT_TRUE(bench.manager.loginTargets().empty());

    xscene::settings::Settings settings;
    settings.loginClose = {"browser"};
    xscene::settings::save_settings(bench.sandbox.path("config/settings.toml"), settings);
    const std::vector<xscene::apply::Target> targets = bench.manager.loginTargets();
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets[0].app, "browser");
    EXPECT_TRUE(bench.desktop.closed.empty());
}

TEST(Manager, TheLoginCountdownCanBeCancelled)
{
    xscene::testing::ManagerBench bench;
    int ticks = 0;

    bench.manager.cancelLogin(); // of no countdown: forgotten
    EXPECT_TRUE(bench.manager.waitLogin([&ticks](const int) {++ticks;}));
    EXPECT_EQ(ticks, xscene::settings::Settings{}.loginDelay);
    EXPECT_FALSE(bench.manager.waitLogin([&bench](const int) {bench.manager.cancelLogin();}));
}

TEST(Manager, ARecordedMacroHasAPlaceAndAName)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work", "[[terminal]]\n\n[[app]]\nid = \"editor\"\n");
    EXPECT_EQ(bench.manager.macroAfter("work", "", false), "terminal:1");
    EXPECT_EQ(bench.manager.macroAfter("work", "", true), "");
    EXPECT_EQ(bench.manager.macroAfter("work", "app:editor", false), "app:editor");
    EXPECT_THROW((void)bench.manager.macroAfter("work", "terminal:2", false), utils::exception::IException);
    EXPECT_THROW((void)bench.manager.macroAfter("work", "app:nothing", false), utils::exception::IException);
    EXPECT_EQ(bench.manager.macroName("work", ""), "recorded-1");
    EXPECT_EQ(bench.manager.macroName("work", "open"), "open");
}

TEST(Manager, ASavedMacroKeepsTheApprovalOfTheScene)
{
    xscene::testing::ManagerBench bench;

    bench.approved("work");
    bench.manager.saveMacro("work", {"open", "app:editor", {"text:a", "enter"}});
    bench.manager.saveMacro("work", {"open", "app:editor", {"enter"}});
    ASSERT_EQ(bench.manager.scene("work").macros.size(), 1U);
    EXPECT_EQ(bench.manager.scene("work").macros[0].keys, std::vector<std::string>{"enter"});
    EXPECT_TRUE(bench.manager.review("work").approved);
    EXPECT_THROW(bench.manager.saveMacro("work", {"empty", "", {}}), utils::exception::IException);

    bench.write("work", "[[app]]\nid = \"other\"\n");
    bench.manager.saveMacro("work", {"open", "", {"enter"}});
    EXPECT_FALSE(bench.manager.review("work").approved);
}
