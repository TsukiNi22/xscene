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
##  @file editor.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/manage/editor.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>
#include <map>

static x::app::Environment environment(const std::map<std::string, std::string>& values)
{
    return [values](std::string_view name) -> std::optional<std::string> {
        const auto it = values.find(std::string(name));
        if (it == values.end()) return std::nullopt;
        return it->second;
    };
}

TEST(Editor, VisualThenEditorWithTheirArguments)
{
    const xscene::testing::FakeLauncher launcher;

    EXPECT_EQ(xscene::manage::editor_command(environment({{"VISUAL", "code -w"}, {"EDITOR", "ed"}}), launcher, false), (std::vector<std::string>{"code", "-w"}));
    EXPECT_EQ(xscene::manage::editor_command(environment({{"VISUAL", ""}, {"EDITOR", "ed"}}), launcher, false), std::vector<std::string>{"ed"});
}

TEST(Editor, ElseTheFirstInstalled)
{
    xscene::testing::FakeLauncher launcher;

    launcher.programs = {"vi", "vim", "notepad"};
    EXPECT_EQ(xscene::manage::editor_command(environment({}), launcher, false), std::vector<std::string>{"vim"});
    EXPECT_EQ(xscene::manage::editor_command(environment({}), launcher, true), std::vector<std::string>{"notepad"});
}

TEST(Editor, NoneFound)
{
    const xscene::testing::FakeLauncher launcher;

    EXPECT_TRUE(xscene::manage::editor_command(environment({}), launcher, false).empty());
}
