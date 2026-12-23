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
##  @file Protected.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/apply/Protected.hpp"
#include <gtest/gtest.h>
#include <vector>

static xscene::system::Window window(const std::string& app, const long long pid)
{
    return {1, app, "", pid, {}, 1, false};
}

// terminal (100) > shell (101) > xscene (102); a process of xcluster (201) under another terminal (200)
static const std::vector<xscene::system::Process> PROCESSES = {
    {100, 1, "kitty", {}, ""}, {101, 100, "zsh", {}, ""}, {102, 101, "xscene", {}, ""},
    {200, 1, "konsole", {}, ""}, {201, 200, "xcluster-run", {}, ""}, {300, 1, "editor", {}, ""},
};

TEST(Protected, WhatHostsXsceneOrXclusterIsNeverClosed)
{
    const xscene::apply::Protected list(PROCESSES, 102, {});

    EXPECT_TRUE(list.window(window("kitty", 100)));
    EXPECT_TRUE(list.window(window("konsole", 200)));
    EXPECT_TRUE(list.process(PROCESSES[1]));
    EXPECT_TRUE(list.process(PROCESSES[4]));
    EXPECT_FALSE(list.window(window("editor", 300)));
    EXPECT_FALSE(list.process(PROCESSES[5]));
}

TEST(Protected, AProcessShowingTheApplicationIsSpared)
{
    const xscene::apply::Protected list(PROCESSES, 0, {}, {300});

    EXPECT_TRUE(list.window(window("editor", 300)));
    EXPECT_TRUE(list.process(PROCESSES[5]));
}

TEST(Protected, TheShellOfTheDesktopAndTheNamesOfTheList)
{
    const xscene::apply::Protected list(PROCESSES, 102, {"Editor"});

    EXPECT_TRUE(list.window(window("gnome-shell", 0)));
    EXPECT_TRUE(list.window(window("org.kde.plasmashell", 900)));
    EXPECT_TRUE(list.window(window("xscene", 0)));
    EXPECT_TRUE(list.window(window("org.test.Editor", 900)));
    EXPECT_TRUE(list.window(window("editor", 300)));
    EXPECT_FALSE(list.window(window("browser", 0)));
}

TEST(Protected, TheFirstProcessOfTheSystemIsOne)
{
    const xscene::apply::Protected list({}, 0, {});

    EXPECT_TRUE(list.process({1, 0, "init", {}, ""}));
    EXPECT_FALSE(list.process({50, 1, "editor", {}, ""}));
    EXPECT_FALSE(xscene::apply::is_desktop_shell("editor"));
}
