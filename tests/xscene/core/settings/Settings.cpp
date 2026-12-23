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
##  @file Settings.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/settings/Settings.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <fstream>
#include <string>

TEST(Settings, DefaultsWithoutFile)
{
    const x::testkit::Sandbox sandbox;

    EXPECT_EQ(xscene::settings::load_settings(sandbox.path("settings.toml")), xscene::settings::Settings{});
}

TEST(Settings, WhatIsSavedIsLoaded)
{
    const x::testkit::Sandbox sandbox;
    xscene::settings::Settings settings;

    settings.terminal = "kitty";
    settings.theme = "dark";
    settings.keep = {"org.test.Music"};
    settings.protect = {"backup"};
    settings.windowTimeout = 30;
    settings.closeTimeout = 20;
    settings.autoSnapshot = true;
    settings.snapshotInterval = 10;
    settings.loginClose = {"org.test.Updater"};
    settings.loginDelay = 60;
    xscene::settings::save_settings(sandbox.path("config/settings.toml"), settings);
    EXPECT_EQ(xscene::settings::load_settings(sandbox.path("config/settings.toml")), settings);
}

TEST(Settings, AValueOutOfRangeIsBounded)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("settings.toml")) << "theme = \"pink\"\n[load]\nwindow_timeout = 9999\n[login]\ndelay = 0\n";
    const xscene::settings::Settings settings = xscene::settings::load_settings(sandbox.path("settings.toml"));
    EXPECT_EQ(settings.theme, "system");
    EXPECT_EQ(settings.windowTimeout, 300);
    EXPECT_EQ(settings.loginDelay, 5);
}

TEST(Settings, AnInvalidFileIsAnError)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("settings.toml")) << "terminal = \n";
    EXPECT_THROW((void)xscene::settings::load_settings(sandbox.path("settings.toml")), utils::exception::IException);
}
