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
##  @file Snapshot.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/apply/Snapshot.hpp"
#include "fakes/Fakes.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <fstream>
#include <string>

struct SnapshotBench {
    x::testkit::Sandbox sandbox;
    xscene::testing::FakeDesktop desktop;
    xscene::testing::FakeProcesses processes;
    xscene::app::AppCatalog catalog = xscene::app::AppCatalog({sandbox.path("apps")});

    xscene::scene::Scene take(void) {return xscene::apply::take_snapshot({this->desktop, this->processes, this->catalog, this->sandbox.path("home")}, "now");};
};

TEST(Snapshot, ATerminalKeepsItsFolderAndItsTmuxSession)
{
    SnapshotBench bench;

    bench.desktop.open("kitty", 10);
    bench.processes.add(10, 1, "kitty");
    bench.processes.add(11, 10, "zsh", {"zsh"}, bench.sandbox.path("home").string() + "/project");
    bench.processes.add(12, 11, "tmux: client", {"tmux", "attach", "-t", "dev"});
    const xscene::scene::Scene scene = bench.take();

    ASSERT_EQ(scene.terminals.size(), 1U);
    EXPECT_TRUE(scene.apps.empty());
    EXPECT_EQ(scene.terminals[0].app, "kitty");
    EXPECT_EQ(scene.terminals[0].main.pane.cwd, "~/project");
    EXPECT_EQ(scene.terminals[0].tmux, "dev");
    EXPECT_TRUE(scene.terminals[0].main.pane.run.empty());
    EXPECT_EQ(scene.terminals[0].place.workspace, 1);
}

// What a load opens: the terminal runs the client itself, with no shell above it
TEST(Snapshot, ATerminalRunningTmuxItselfKeepsItsSession)
{
    SnapshotBench bench;

    bench.desktop.open("kitty", 10);
    bench.processes.add(10, 1, "kitty");
    bench.processes.add(11, 10, "tmux: client", {"tmux", "attach-session", "-t", "=dev"}, bench.sandbox.path("home").string() + "/project");
    const xscene::scene::Scene scene = bench.take();

    ASSERT_EQ(scene.terminals.size(), 1U);
    EXPECT_EQ(scene.terminals[0].tmux, "dev");
    EXPECT_EQ(scene.terminals[0].main.pane.cwd, "~/project");
}

TEST(Snapshot, AnApplicationKeepsItsUrlsAndFiles)
{
    SnapshotBench bench;
    const std::string file = bench.sandbox.path("notes.txt").string();

    std::ofstream{file} << "text";
    bench.desktop.open("editor", 20);
    bench.desktop.open("editor", 20);
    bench.processes.add(20, 1, "editor", {"/usr/bin/editor", "--new", "https://example.org", file, "relative"});
    const xscene::scene::Scene scene = bench.take();

    ASSERT_EQ(scene.apps.size(), 2U);
    EXPECT_EQ(scene.apps[0].id, "editor");
    EXPECT_EQ(scene.apps[0].urls, std::vector<std::string>{"https://example.org"});
    EXPECT_EQ(scene.apps[0].files.size(), 1U);
    EXPECT_TRUE(scene.apps[1].urls.empty()); // given once for the process
}

TEST(Snapshot, TheShellTheDesktopAndItselfAreLeftOut)
{
    SnapshotBench bench;

    bench.desktop.open("gnome-shell", 5);
    bench.desktop.open("xscene", 30);
    bench.desktop.open("other", bench.processes.own);
    EXPECT_TRUE(bench.take().apps.empty());
    EXPECT_TRUE(bench.take().terminals.empty());
}

TEST(Snapshot, ADesktopWithoutWindowsIsAnError)
{
    SnapshotBench bench;

    bench.desktop.reachable = false;
    EXPECT_THROW((void)bench.take(), utils::exception::IException);
}
