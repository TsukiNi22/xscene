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
##  @file DesktopAdapter.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/platform/DesktopAdapter.hpp"
#include <x/testkit/desktop/FakeWindows.hpp>
#include <gtest/gtest.h>
#include <memory>
#include <string>

TEST(DesktopAdapter, TheWindowsOfTheBackendAreGiven)
{
    std::unique_ptr<x::testkit::FakeWindows> windows = std::make_unique<x::testkit::FakeWindows>();
    x::desktop::WindowInfo info;

    info.app = "editor";
    info.title = "notes";
    info.pid = 42;
    const std::uint64_t id = windows->open(info);
    xscene::platform::DesktopAdapter desktop(std::move(windows));

    ASSERT_TRUE(desktop.available());
    EXPECT_EQ(desktop.name(), "fake");
    ASSERT_EQ(desktop.list().size(), 1U);
    EXPECT_EQ(desktop.list()[0].id, id);
    EXPECT_EQ(desktop.list()[0].app, "editor");
    EXPECT_EQ(desktop.list()[0].pid, 42);
    EXPECT_TRUE(desktop.place(id, {10, 20, 300, 200}));
    EXPECT_EQ(desktop.list()[0].frame, (x::desktop::Rect{10, 20, 300, 200}));
    EXPECT_TRUE(desktop.close(id));
    EXPECT_TRUE(desktop.list().empty());
}

TEST(DesktopAdapter, WithoutBackendNothingIsDone)
{
    xscene::platform::DesktopAdapter desktop{std::unique_ptr<x::desktop::IWindows>()};

    EXPECT_FALSE(desktop.available());
    EXPECT_EQ(desktop.name(), "none");
    EXPECT_TRUE(desktop.list().empty());
    EXPECT_FALSE(desktop.place(1, {0, 0, 1, 1}));
    EXPECT_FALSE(desktop.moveToWorkspace(1, 2));
    EXPECT_FALSE(desktop.activate(1));
    EXPECT_FALSE(desktop.close(1));
}

TEST(DesktopAdapter, TheReasonOfNoBackendIsKept)
{
    x::desktop::WindowsOptions options;
    options.session = x::desktop::Session{}; // no graphical session

    const xscene::platform::DesktopAdapter desktop(options);

    EXPECT_FALSE(desktop.available());
    EXPECT_FALSE(desktop.error().empty());
}
