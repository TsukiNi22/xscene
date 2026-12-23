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
##  @file Loader.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/apply/Loader.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>

// A loader over the fake system: every started program opens one window of its name
struct LoaderBench {
    xscene::testing::FakeLauncher launcher;
    xscene::testing::FakeDesktop desktop;
    xscene::app::AppCatalog catalog{{}};
    xscene::terminal::Opener opener{launcher, {{}, "/bin/sh", "/home/nobody", x::desktop::Compositor::Unknown, false}};
    std::chrono::milliseconds slept{0};
    xscene::apply::Loader loader{
        {launcher, desktop, catalog, opener, [this](const std::chrono::milliseconds time) {this->slept += time;}},
        {"/home/nobody", std::chrono::seconds(5)},
    };

    LoaderBench(void)
    {
        this->launcher.programs = {"kitty", "editor", "browser"};
        this->launcher.onStart = [this](const xscene::system::Launch& launch, const long long pid) {
            (void)this->desktop.open(launch.argv.front(), pid);
        };
    }
};

static xscene::scene::Scene project(void)
{
    xscene::scene::Scene scene;
    xscene::scene::Terminal terminal;
    xscene::scene::App app;

    scene.name = "work";
    terminal.place.workspace = 2;
    scene.terminals.push_back(terminal);
    app.id = "editor";
    app.place.frame = x::desktop::Rect{0, 0, 800, 600};
    scene.apps.push_back(app);
    return scene;
}

TEST(Loader, EverythingIsStartedAndPlaced)
{
    LoaderBench bench;

    const xscene::apply::LoadReport report = bench.loader.load(project(), false);
    EXPECT_TRUE(report.ok());
    EXPECT_EQ(bench.launcher.started.size(), 2U);
    ASSERT_EQ(bench.desktop.moved.size(), 1U);
    EXPECT_EQ(bench.desktop.moved[0].second, 2);
    ASSERT_EQ(bench.desktop.placed.size(), 1U);
    EXPECT_NE(bench.desktop.placed[0].first, bench.desktop.moved[0].first);
    ASSERT_EQ(report.opened.size(), 2U);
    EXPECT_EQ(report.opened[0].windows.size(), 1U);
}

TEST(Loader, DryRunStartsNothing)
{
    LoaderBench bench;

    const xscene::apply::LoadReport report = bench.loader.load(project(), true);
    EXPECT_TRUE(bench.launcher.started.empty());
    EXPECT_TRUE(report.opened.empty());
    ASSERT_EQ(report.items.size(), 2U);
    EXPECT_EQ(report.items[0].status, xscene::apply::ItemStatus::Planned);
}

TEST(Loader, AFailedItemDoesNotStopTheOthers)
{
    LoaderBench bench;
    xscene::scene::Scene scene = project();

    scene.apps.insert(scene.apps.begin(), xscene::scene::App{"ghost", {}, {}, {}, "", {}});
    const xscene::apply::LoadReport report = bench.loader.load(scene, false);
    EXPECT_FALSE(report.ok());
    EXPECT_EQ(report.items[1].status, xscene::apply::ItemStatus::Failed);
    EXPECT_EQ(bench.launcher.started.size(), 2U);
}

TEST(Loader, AnOpenApplicationIsNotStartedAgain)
{
    LoaderBench bench;
    const std::uint64_t window = bench.desktop.open("editor");
    xscene::scene::Scene scene = project();

    scene.terminals.clear();
    const xscene::apply::LoadReport report = bench.loader.load(scene, false);
    EXPECT_TRUE(bench.launcher.started.empty());
    EXPECT_EQ(report.items.at(0).status, xscene::apply::ItemStatus::Skipped);
    ASSERT_EQ(bench.desktop.placed.size(), 1U);
    EXPECT_EQ(bench.desktop.placed[0].first, window);
}

TEST(Loader, WithoutDesktopItStillLoadsAndSaysIt)
{
    LoaderBench bench;

    bench.desktop.reachable = false;
    const xscene::apply::LoadReport report = bench.loader.load(project(), false);
    EXPECT_TRUE(report.ok());
    EXPECT_EQ(bench.launcher.started.size(), 2U);
    EXPECT_NE(report.items.at(0).detail.find("not placed"), std::string::npos);
    EXPECT_EQ(bench.slept.count(), 0);
}

TEST(Loader, AWindowWhichNeverComesIsReportedAfterTheTimeout)
{
    LoaderBench bench;

    bench.launcher.onStart = {};
    const xscene::apply::LoadReport report = bench.loader.load(project(), false);
    EXPECT_NE(report.items.at(0).detail.find("not found"), std::string::npos);
    EXPECT_GE(bench.slept, std::chrono::seconds(10)); // five for each window
}

TEST(Loader, TheNewWindowNothingWaitedForIsNotedToo)
{
    LoaderBench bench;
    xscene::scene::Scene scene;
    xscene::scene::App app;

    app.id = "editor";
    app.args = {"notes"};
    scene.apps.push_back(app);
    const std::uint64_t old = bench.desktop.open("editor");
    const xscene::apply::LoadReport report = bench.loader.load(scene, false);
    ASSERT_EQ(report.opened.size(), 1U);
    ASSERT_EQ(report.opened[0].windows.size(), 1U);
    EXPECT_NE(report.opened[0].windows[0], old);
}

TEST(Loader, MacrosRunAfterTheirItem)
{
    LoaderBench bench;
    xscene::scene::Scene scene = project();
    std::vector<std::string> order;

    scene.macros = {{"last", "", {"enter"}}, {"first", "terminal:1", {"enter"}}, {"lost", "app:none", {"enter"}}};
    bench.loader.onProgress([&order](const xscene::apply::ItemReport& item) {order.push_back(item.label);});
    bench.loader.onMacro([](const xscene::scene::Macro& macro, const std::optional<std::uint64_t>) {
        return xscene::apply::ItemReport{"macro " + macro.name, xscene::apply::ItemStatus::Done, ""};
    });
    const xscene::apply::LoadReport report = bench.loader.load(scene, false);
    EXPECT_EQ(order, (std::vector<std::string>{"terminal 1", "macro first", "app editor", "macro last", "macro lost"}));
    EXPECT_EQ(report.items.back().status, xscene::apply::ItemStatus::Failed);
}

TEST(Loader, MacrosWithoutRunnerAreSkipped)
{
    LoaderBench bench;
    xscene::scene::Scene scene;

    scene.macros = {{"type", "", {"enter"}}};
    EXPECT_EQ(bench.loader.load(scene, false).items.at(0).status, xscene::apply::ItemStatus::Skipped);
}
