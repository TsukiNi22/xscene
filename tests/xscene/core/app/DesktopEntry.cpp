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
##  @file DesktopEntry.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/app/DesktopEntry.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xscene::app::DesktopEntry entry(const std::string& exec)
{
    xscene::app::DesktopEntry result;

    result.name = "Editor";
    result.exec = exec;
    return result;
}

/* Parsing */
TEST(DesktopEntry, TheMainGroupIsRead)
{
    const std::optional<xscene::app::DesktopEntry> result = xscene::app::parse_desktop_entry("org.test.Editor",
        "# comment\n[Desktop Entry]\r\nType=Application\r\nName = Editor\r\nExec=editor %F\r\nStartupWMClass=ed\r\n"
        "[Desktop Action new]\nExec=editor --new\n");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->id, "org.test.Editor");
    EXPECT_EQ(result->name, "Editor");
    EXPECT_EQ(result->exec, "editor %F");
    EXPECT_EQ(result->wmClass, "ed");
    EXPECT_FALSE(result->hidden);
}

TEST(DesktopEntry, OnlyApplications)
{
    EXPECT_FALSE(xscene::app::parse_desktop_entry("a", "[Desktop Entry]\nType=Link\n").has_value());
    EXPECT_FALSE(xscene::app::parse_desktop_entry("a", "").has_value());
}

/* Exec line */
TEST(DesktopEntry, QuotedArguments)
{
    EXPECT_EQ(xscene::app::split_exec("\"/opt/my app/run\"  --name \"a \\\"b\\\"\" \"\""),
              (std::vector<std::string>{"/opt/my app/run", "--name", "a \"b\"", ""}));
    EXPECT_TRUE(xscene::app::split_exec("   ").empty());
}

TEST(DesktopEntry, AListTakesEveryItemAtOnce)
{
    EXPECT_EQ(xscene::app::exec_commands(entry("editor %F"), {"a", "b"}),
              (std::vector<std::vector<std::string>>{{"editor", "a", "b"}}));
}

TEST(DesktopEntry, ASingleItemCodeGivesOneCommandPerItem)
{
    EXPECT_EQ(xscene::app::exec_commands(entry("editor %u"), {"a", "b"}),
              (std::vector<std::vector<std::string>>{{"editor", "a"}, {"editor", "b"}}));
}

TEST(DesktopEntry, FieldCodes)
{
    EXPECT_EQ(xscene::app::exec_commands(entry("editor %i --title=%c %% %U"), {}),
              (std::vector<std::vector<std::string>>{{"editor", "--title=Editor", "%"}}));
    EXPECT_EQ(xscene::app::exec_commands(entry("editor"), {"a"}),
              (std::vector<std::vector<std::string>>{{"editor", "a"}}));
}

TEST(DesktopEntry, NoExecNoCommand)
{
    EXPECT_TRUE(xscene::app::exec_commands(entry(""), {"a"}).empty());
}

TEST(DesktopEntry, TurnedOffAtTheStart)
{
    const std::string entry = "[Desktop Entry]\nType=Application\nName=Sync\nExec=sync\n";

    EXPECT_TRUE(xscene::app::parse_desktop_entry("sync", entry)->autostart);
    EXPECT_FALSE(xscene::app::parse_desktop_entry("sync", entry + "X-GNOME-Autostart-enabled=false\n")->autostart);
    // An override may only say it is hidden
    ASSERT_TRUE(xscene::app::parse_desktop_entry("sync", "[Desktop Entry]\nHidden=true\n").has_value());
}
