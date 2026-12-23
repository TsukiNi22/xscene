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
##  @file Record.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/apply/Record.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <fstream>
#include <vector>

TEST(Record, TheWindowsElseTheProgramsOfALoad)
{
    xscene::apply::Record record;
    xscene::apply::LoadReport report;
    const std::vector<xscene::system::Window> windows = {{7, "editor", "notes", 10, {}, 1, false}};
    const std::vector<xscene::system::Process> processes = {{11, 1, "daemon", {}, ""}};

    report.opened = {{"app editor", {10}, {7}, ""}, {"app daemon", {11}, {}, ""}, {"terminal 1", {12}, {}, "work"}};
    xscene::apply::record_opened(record, report, windows, processes);
    xscene::apply::record_opened(record, report, windows, processes);
    EXPECT_EQ(record.targets, (std::vector<xscene::apply::Target>{{7, 10, "editor", "notes"}, {0, 11, "daemon", ""}}));
    EXPECT_EQ(record.sessions, std::vector<std::string>{"work"});
}

TEST(Record, SavedReadAndRemoved)
{
    const x::testkit::Sandbox sandbox;
    const xscene::apply::RecordStore store(sandbox.path("loaded"));
    const xscene::apply::Record record{"first", {{7, 10, "editor", "notes"}}, {"work"}};

    EXPECT_TRUE(store.load("work").targets.empty());
    store.save("work", record);
    EXPECT_EQ(store.load("work"), record);
    store.remove("work");
    EXPECT_TRUE(store.load("work").boot.empty());
    EXPECT_NO_THROW(store.remove("work"));
}

TEST(Record, ABrokenFileAndAWrongNameAreErrors)
{
    const x::testkit::Sandbox sandbox;
    const xscene::apply::RecordStore store(sandbox.path("loaded"));

    EXPECT_THROW((void)store.load("../work"), utils::exception::IException);
    store.save("work", {});
    std::ofstream(sandbox.path("loaded") / "work.json") << "{";
    EXPECT_THROW((void)store.load("work"), utils::exception::IException);
}
