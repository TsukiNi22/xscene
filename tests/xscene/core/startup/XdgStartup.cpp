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
##  @file XdgStartup.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/startup/XdgStartup.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// The autostart folders of a user and of the system, in a sandbox
struct StartupBench {
    x::testkit::Sandbox sandbox;
    xscene::startup::XdgStartup startup{{sandbox.path("user"), {sandbox.path("system")}, sandbox.path("journal")}};

    void write(const std::string& file, const std::string& content) const
    {
        std::filesystem::create_directories(this->sandbox.path(file).parent_path());
        std::ofstream(this->sandbox.path(file), std::ios::binary) << content;
    }

    std::string read(const std::string& file) const
    {
        std::ostringstream content;

        content << std::ifstream(this->sandbox.path(file), std::ios::binary).rdbuf();
        return content.str();
    }
};

static const std::string ENTRY = "[Desktop Entry]\nType=Application\nName=Sync\nExec=sync --start\n";

TEST(XdgStartup, TheUserDecidesOverTheSystem)
{
    const StartupBench bench;

    bench.write("system/sync.desktop", ENTRY);
    std::vector<xscene::startup::Entry> entries = bench.startup.list();
    ASSERT_EQ(entries.size(), 1U);
    EXPECT_EQ(entries[0].id, "sync");
    EXPECT_EQ(entries[0].name, "Sync");
    EXPECT_TRUE(entries[0].enabled);
    EXPECT_TRUE(entries[0].system);

    bench.write("user/sync.desktop", "[Desktop Entry]\nHidden=true\n");
    entries = bench.startup.list();
    ASSERT_EQ(entries.size(), 1U);
    EXPECT_FALSE(entries[0].enabled);
    EXPECT_FALSE(entries[0].disabledHere);
}

TEST(XdgStartup, ASystemEntryIsDisabledByAnOverride)
{
    StartupBench bench;

    bench.write("system/sync.desktop", ENTRY);
    EXPECT_TRUE(bench.startup.disable("sync"));
    EXPECT_FALSE(bench.startup.disable("sync"));
    EXPECT_EQ(bench.read("system/sync.desktop"), ENTRY);
    ASSERT_EQ(bench.startup.list().size(), 1U);
    EXPECT_FALSE(bench.startup.list()[0].enabled);
    EXPECT_TRUE(bench.startup.list()[0].disabledHere);

    bench.startup.enable("sync");
    EXPECT_FALSE(std::filesystem::exists(bench.sandbox.path("user/sync.desktop")));
    EXPECT_TRUE(bench.startup.list()[0].enabled);
}

TEST(XdgStartup, AFileOfTheUserIsPutBackByteForByte)
{
    StartupBench bench;
    const std::string original = ENTRY + "Hidden=false\n\n[Other]\nKey=value\n";

    bench.write("user/sync.desktop", original);
    EXPECT_TRUE(bench.startup.disable("sync"));
    EXPECT_NE(bench.read("user/sync.desktop").find("Hidden=true"), std::string::npos);
    bench.startup.enable("sync");
    EXPECT_EQ(bench.read("user/sync.desktop"), original);
}

#ifndef _WIN32
    TEST(XdgStartup, ALinkIsReplacedThenPutBack)
    {
        StartupBench bench;
        const std::filesystem::path file = bench.sandbox.path("user/sync.desktop");

        bench.write("elsewhere/sync.desktop", ENTRY);
        std::filesystem::create_directories(file.parent_path());
        std::filesystem::create_symlink(bench.sandbox.path("elsewhere/sync.desktop"), file);
        EXPECT_TRUE(bench.startup.disable("sync"));
        EXPECT_FALSE(std::filesystem::is_symlink(file));
        EXPECT_EQ(bench.read("elsewhere/sync.desktop"), ENTRY);
        bench.startup.enable("sync");
        ASSERT_TRUE(std::filesystem::is_symlink(file));
        EXPECT_EQ(std::filesystem::read_symlink(file), bench.sandbox.path("elsewhere/sync.desktop"));
    }

    TEST(XdgStartup, TheFoldersOfTheEnvironment)
    {
        const x::app::Environment environment = [](std::string_view name) -> std::optional<std::string> {
            if (name == "XDG_CONFIG_HOME") return "/config";
            if (name == "XDG_CONFIG_DIRS") return "/first:relative:/second";
            return std::nullopt;
        };
        const xscene::startup::XdgFolders folders = xscene::startup::xdg_folders(environment, "/home", "/state");

        EXPECT_EQ(folders.user, "/config/autostart");
        EXPECT_EQ(folders.system, (std::vector<std::filesystem::path>{"/first/autostart", "/second/autostart"}));
        EXPECT_EQ(folders.journal, "/state/startup");

        const xscene::startup::XdgFolders defaults = xscene::startup::xdg_folders([](std::string_view) -> std::optional<std::string> {return std::nullopt;}, "/home", "/state");
        EXPECT_EQ(defaults.user, "/home/.config/autostart");
        EXPECT_EQ(defaults.system, std::vector<std::filesystem::path>{"/etc/xdg/autostart"});
    }
#endif

TEST(XdgStartup, AFileChangedSinceIsLeftAsItIs)
{
    StartupBench bench;

    bench.write("system/sync.desktop", ENTRY);
    EXPECT_TRUE(bench.startup.disable("sync"));
    bench.write("user/sync.desktop", "changed\n");
    EXPECT_THROW(bench.startup.enable("sync"), utils::exception::IException);
    EXPECT_EQ(bench.read("user/sync.desktop"), "changed\n");
}

TEST(XdgStartup, OnlyKnownEntries)
{
    StartupBench bench;

    bench.write("system/sync.desktop", ENTRY);
    EXPECT_THROW((void)bench.startup.disable("../sync"), utils::exception::IException);
    EXPECT_THROW(bench.startup.enable("sync"), utils::exception::IException); // not disabled here
}

TEST(XdgStartup, RestorePutsEverythingBack)
{
    StartupBench bench;

    bench.write("system/sync.desktop", ENTRY);
    bench.write("user/chat.desktop", ENTRY);
    EXPECT_TRUE(bench.startup.disable("sync"));
    EXPECT_TRUE(bench.startup.disable("chat"));
    const std::vector<xscene::startup::Change> changes = bench.startup.restore();
    ASSERT_EQ(changes.size(), 2U);
    for (const xscene::startup::Change& change: changes)
        EXPECT_TRUE(change.done) << change.detail;
    for (const xscene::startup::Entry& entry: bench.startup.list())
        EXPECT_TRUE(entry.enabled) << entry.id;
    EXPECT_TRUE(bench.startup.restore().empty());
}
