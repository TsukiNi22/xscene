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
##  @file request.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xscene/ui/cli/request.hpp"
#include <initializer_list>
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xscene::ui::cli::Request parse(const std::initializer_list<const char*> words)
{
    utils::arguments::ArgParser parser;
    std::vector<const char*> argv = {"xscene"};

    argv.insert(argv.end(), words);
    xscene::ui::cli::setup_parser(parser);
    return xscene::ui::cli::parse_request(parser, static_cast<int>(argv.size()), argv.data());
}

TEST(Request, NothingAskedIsTheInterface)
{
    EXPECT_TRUE(parse({}).command.empty());
}

TEST(Request, CommandTargetAndFlags)
{
    const xscene::ui::cli::Request load = parse({"load", "work", "--dry-run"});
    EXPECT_EQ(load.command, "load");
    EXPECT_EQ(load.targets, std::vector<std::string>{"work"});
    EXPECT_TRUE(load.dryRun);

    EXPECT_EQ(parse({"import", "shared.toml", "--name", "mine"}).name, "mine");
    EXPECT_EQ(parse({"import", "--name", "mine", "shared.toml"}).targets, std::vector<std::string>{"shared.toml"});
    EXPECT_TRUE(parse({"remove", "work", "-y"}).yes);
    EXPECT_TRUE(parse({"--json", "list"}).common.json);
    EXPECT_EQ(parse({"--gui"}).common.interface, x::app::Interface::Gui);
}

TEST(Request, TheCommandsOfTheSession)
{
    EXPECT_EQ(parse({"close", "work"}).targets, std::vector<std::string>{"work"});
    EXPECT_EQ(parse({"auto", "on"}).targets, std::vector<std::string>{"on"});
    EXPECT_EQ(parse({"restore"}).command, "restore");
    EXPECT_EQ(parse({"watch"}).command, "watch");
    EXPECT_TRUE(parse({"--gui", "--background"}).background);
    EXPECT_THROW((void)parse({"close"}), utils::exception::IException);
    EXPECT_THROW((void)parse({"restore", "work"}), utils::exception::IException);
}

TEST(Request, TheCommandsOfTheStart)
{
    EXPECT_TRUE(parse({"startup"}).targets.empty());
    EXPECT_EQ(parse({"startup", "disable", "sync"}).targets, (std::vector<std::string>{"disable", "sync"}));
    EXPECT_EQ(parse({"login", "cancel"}).targets, std::vector<std::string>{"cancel"});
    EXPECT_EQ(parse({"login"}).command, "login");
    EXPECT_THROW((void)parse({"login", "on", "off"}), utils::exception::IException);
}

TEST(Request, TheFlagsOfARecording)
{
    const xscene::ui::cli::Request record = parse({"record", "--after", "app:firefox", "work", "--name", "open"});

    EXPECT_EQ(record.command, "record");
    EXPECT_EQ(record.targets, std::vector<std::string>{"work"});
    EXPECT_EQ(record.after, "app:firefox");
    EXPECT_EQ(record.name, "open");
    EXPECT_FALSE(record.global);
    EXPECT_TRUE(parse({"record", "work", "--global"}).global);
    EXPECT_THROW((void)parse({"record"}), utils::exception::IException);
}

TEST(Request, WhatIsNotACommandIsRefused)
{
    EXPECT_THROW((void)parse({"fly"}), utils::exception::IException);
    EXPECT_THROW((void)parse({"show"}), utils::exception::IException);
    EXPECT_THROW((void)parse({"list", "extra"}), utils::exception::IException);
}

TEST(Request, EveryCommandIsCompleted)
{
    const x::app::Completion completion = xscene::ui::cli::completion();

    EXPECT_EQ(completion.program, "xscene");
    EXPECT_EQ(completion.commands.size(), 16U);
}
