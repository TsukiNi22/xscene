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
##  @file WindowsStartup.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/startup/WindowsStartup.hpp"
#include "fakes/Fakes.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <fstream>
#include <string>
#include <vector>
#include <map>

static const std::string VERSION_KEY = "Software\\Microsoft\\Windows\\CurrentVersion\\";
static const std::string USER_RUN = "HKCU\\" + VERSION_KEY + "Run";
static const std::string MACHINE_RUN = "HKLM\\" + VERSION_KEY + "Run";
static const std::string USER_STATES = "HKCU\\" + VERSION_KEY + "Explorer\\StartupApproved\\Run";

// A registry held in memory, answered like reg.exe does
struct WindowsBench {
    x::testkit::Sandbox sandbox;
    xscene::testing::FakeLauncher launcher;
    std::map<std::string, std::map<std::string, std::string>> registry; // <key, <name, data>>
    bool refuses = false; // of add and delete
    xscene::startup::WindowsStartup startup{launcher, {sandbox.path("user"), sandbox.path("common"), sandbox.path("state/journal")}};

    WindowsBench()
    {
        this->launcher.onRun = [this](const xscene::system::Launch& launch) {return this->answer(launch.argv);};
    }

    xscene::system::RunResult answer(const std::vector<std::string>& argv)
    {
        const std::string& action = argv.at(1);
        const std::string& key = argv.at(2);

        if (action == "query") {
            if (!this->registry.contains(key)) return {1, "ERROR: not found\r\n"};
            std::string output = "\r\n" + key + "\r\n";
            for (const auto &[name, data]: this->registry.at(key))
                output += "    " + name + "    REG_SZ    " + data + "\r\n";
            return {0, output};
        }
        if (this->refuses) return {1, "ERROR: access denied"};
        if (action == "add") this->registry[key][argv.at(4)] = argv.at(8);
        else this->registry[key].erase(argv.at(4));
        return {0, ""};
    }
};

TEST(WindowsStartup, TheKeysAndTheFoldersAreListed)
{
    WindowsBench bench;

    bench.registry[USER_RUN]["Sync App"] = "\"C:\\sync.exe\" /background";
    bench.registry[MACHINE_RUN]["Agent"] = "agent.exe";
    std::filesystem::create_directories(bench.sandbox.path("user"));
    std::ofstream(bench.sandbox.path("user/Chat.lnk")) << "link";
    std::ofstream(bench.sandbox.path("user/desktop.ini")) << "ini";

    const std::vector<xscene::startup::Entry> entries = bench.startup.list();
    ASSERT_EQ(entries.size(), 3U);
    EXPECT_EQ(entries[0].id, "Sync App");
    EXPECT_EQ(entries[0].command, "\"C:\\sync.exe\" /background");
    EXPECT_TRUE(entries[0].enabled);
    EXPECT_FALSE(entries[0].system);
    EXPECT_TRUE(entries[1].system);
    EXPECT_EQ(entries[2].id, "Chat.lnk");
    EXPECT_EQ(entries[2].name, "Chat");
}

TEST(WindowsStartup, ADisabledEntryIsRestored)
{
    WindowsBench bench;

    bench.registry[USER_RUN]["Sync"] = "sync.exe";
    EXPECT_TRUE(bench.startup.disable("Sync"));
    EXPECT_EQ(bench.registry[USER_STATES]["Sync"], "030000000000000000000000");
    EXPECT_FALSE(bench.startup.disable("Sync"));
    EXPECT_TRUE(bench.startup.list().at(0).disabledHere);

    const std::vector<xscene::startup::Change> changes = bench.startup.restore();
    ASSERT_EQ(changes.size(), 1U);
    EXPECT_TRUE(changes[0].done);
    EXPECT_FALSE(bench.registry[USER_STATES].contains("Sync"));
    EXPECT_TRUE(bench.startup.restore().empty());
}

TEST(WindowsStartup, TheStateBeforeIsPutBack)
{
    WindowsBench bench;

    bench.registry[USER_RUN]["Sync"] = "sync.exe";
    bench.registry[USER_STATES]["Sync"] = "020000000000000000000000";
    ASSERT_TRUE(bench.startup.disable("Sync"));
    bench.startup.enable("Sync");
    EXPECT_EQ(bench.registry[USER_STATES]["Sync"], "020000000000000000000000");
}

TEST(WindowsStartup, WhatOthersChangedIsLeft)
{
    WindowsBench bench;

    bench.registry[USER_RUN]["Sync"] = "sync.exe";
    ASSERT_TRUE(bench.startup.disable("Sync"));
    bench.registry[USER_STATES]["Sync"] = "030000000011223344556677";
    EXPECT_THROW(bench.startup.enable("Sync"), utils::exception::IException);
    EXPECT_EQ(bench.registry[USER_STATES]["Sync"], "030000000011223344556677");
}

TEST(WindowsStartup, RefusedChangesAreSaid)
{
    WindowsBench bench;

    bench.registry[USER_RUN]["Sync"] = "sync.exe";
    bench.registry[MACHINE_RUN]["Agent"] = "agent.exe";
    EXPECT_THROW((void)bench.startup.disable("Agent"), utils::exception::IException);
    EXPECT_THROW((void)bench.startup.disable("Unknown"), utils::exception::IException);
    EXPECT_THROW(bench.startup.enable("Sync"), utils::exception::IException);

    bench.refuses = true;
    EXPECT_THROW((void)bench.startup.disable("Sync"), utils::exception::IException);
    EXPECT_TRUE(bench.startup.restore().empty());
}
