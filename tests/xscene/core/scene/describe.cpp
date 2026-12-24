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
##  @file describe.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/scene/describe.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>

static bool has_line(const std::vector<std::string>& lines, const std::string& part)
{
    return std::ranges::any_of(lines, [&part](const std::string& line) {return line.find(part) != std::string::npos;});
}

TEST(Describe, ControlCharactersAreShown)
{
    EXPECT_EQ(xscene::scene::printable("a\x1b[2Jb\n"), "a\\x1b[2Jb\\x0a"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    EXPECT_EQ(xscene::scene::printable("caf\xc3\xa9"), "caf\xc3\xa9");
}

TEST(Describe, EveryCommandAndStepIsListed)
{
    xscene::scene::Scene scene;
    xscene::scene::Terminal terminal;

    scene.closeOthers = true;
    terminal.main.pane.run = {"rm -rf build"};
    terminal.tabs.push_back({"server", {"", {"make run"}}, {}});
    scene.terminals.push_back(terminal);
    scene.apps.push_back({"firefox", {"https://example.org"}, {}, {}, "", {}});
    scene.macros.push_back({"type", "", {"text:hello", "enter"}});

    const std::vector<std::string> lines = xscene::scene::describe_scene(scene);
    EXPECT_TRUE(has_line(lines, "closes the other windows"));
    EXPECT_TRUE(has_line(lines, "run: rm -rf build"));
    EXPECT_TRUE(has_line(lines, "run: make run"));
    EXPECT_TRUE(has_line(lines, "https://example.org"));
    EXPECT_TRUE(has_line(lines, "text:hello"));
}

TEST(Describe, AHiddenEscapeInACommandCannotChangeTheScreen)
{
    xscene::scene::Scene scene;
    xscene::scene::Terminal terminal;

    terminal.main.pane.run = {"evil\r\x1b[Kecho ok"}; // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    scene.terminals.push_back(terminal);
    for (const std::string& line: xscene::scene::describe_scene(scene)) {
        EXPECT_EQ(line.find('\x1b'), std::string::npos);
        EXPECT_EQ(line.find('\r'), std::string::npos);
    }
}
