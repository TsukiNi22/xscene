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
##  @file Closer.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/Closer.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <cstdint>
#include <chrono>
#include <vector>

// A closer over the fake system: one second given to close, "music" protected
struct CloserBench {
    xscene::testing::FakeDesktop desktop;
    xscene::testing::FakeProcesses processes;
    std::chrono::milliseconds slept{0};
    xscene::apply::Closer closer{
        {desktop, processes, [this](const std::chrono::milliseconds time) {this->slept += time;}},
        {{"music"}, {}, std::chrono::seconds(1)},
    };
};

TEST(Closer, OthersLeaveTheKeptAndTheProtected)
{
    CloserBench bench;

    (void)bench.desktop.open("editor", 10);
    (void)bench.desktop.open("music", 20);
    (void)bench.desktop.open("gnome-shell", 30);
    (void)bench.desktop.open("browser", 40, "page");
    const std::vector<xscene::apply::Target> targets = bench.closer.others({"editor"});
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(xscene::apply::describe_target(targets[0]), "browser - page");

    bench.desktop.reachable = false;
    EXPECT_TRUE(bench.closer.others({}).empty());
}

TEST(Closer, TheyAreAskedAndNeverKilled)
{
    CloserBench bench;

    (void)bench.desktop.open("browser", 40);
    EXPECT_TRUE(bench.closer.close(bench.closer.others({})).empty());
    EXPECT_EQ(bench.desktop.closed.size(), 1U);
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Closer, AWindowWhichStaysIsLeftOpenAfterTheTimeout)
{
    CloserBench bench;
    std::size_t open = 0;

    (void)bench.desktop.open("browser", 40);
    bench.desktop.kept.insert(bench.desktop.open("editor", 10));
    const std::vector<xscene::apply::Target> left = bench.closer.close(bench.closer.others({}), [&open](const std::size_t count) {open = count;});
    EXPECT_EQ(left.size(), 1U);
    EXPECT_EQ(open, 1U);
    EXPECT_GE(bench.slept, std::chrono::seconds(1));
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Closer, ForceKillsTheProcess)
{
    CloserBench bench;

    bench.processes.add(50, 1, "daemon");
    EXPECT_TRUE(bench.closer.force({{0, 50, "daemon", ""}}).empty());
    EXPECT_EQ(bench.processes.killed, std::vector<long long>{50});

    bench.processes.add(60, 1, "daemon");
    bench.processes.stubborn = true;
    EXPECT_EQ(bench.closer.force({{0, 60, "daemon", ""}}).size(), 1U);
}

TEST(Closer, AProcessWithAnotherWindowIsNotKilled)
{
    CloserBench bench;
    const std::uint64_t first = bench.desktop.open("editor", 40);

    (void)bench.desktop.open("editor", 40);
    EXPECT_EQ(bench.closer.force({{first, 40, "editor", ""}}).size(), 1U);
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Closer, WhatIsProtectedOrReusedIsNotTouched)
{
    CloserBench bench;
    const std::uint64_t shell = bench.desktop.open("gnome-shell", 30);
    const std::uint64_t browser = bench.desktop.open("browser", 40);

    // The second identifier was of an editor when the list was made
    EXPECT_TRUE(bench.closer.close({{shell, 30, "gnome-shell", ""}, {browser, 40, "editor", ""}}).empty());
    EXPECT_TRUE(bench.closer.force({{shell, 30, "gnome-shell", ""}}).empty());
    EXPECT_TRUE(bench.desktop.closed.empty());
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Closer, NamedTakesTheWindowsAndTheHiddenPrograms)
{
    CloserBench bench;

    (void)bench.desktop.open("browser", 40);
    (void)bench.desktop.open("editor", 10);
    (void)bench.desktop.open("music", 20);
    bench.processes.add(40, 1, "browser");
    bench.processes.add(41, 40, "browser"); // a part of the one with a window
    bench.processes.add(50, 1, "updater");
    bench.processes.add(51, 50, "updater"); // closed by its parent
    bench.processes.add(20, 1, "music");

    const std::vector<xscene::apply::Target> targets = bench.closer.named({"browser", "updater", "music"});
    ASSERT_EQ(targets.size(), 2U); // music is protected
    EXPECT_EQ(targets[0].app, "browser");
    EXPECT_NE(targets[0].window, 0U);
    EXPECT_EQ(targets[1].pid, 50);
    EXPECT_EQ(targets[1].window, 0U);
    EXPECT_TRUE(bench.closer.named({}).empty());
}
