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
