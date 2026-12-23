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
##  @file drivers.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/terminal/drivers.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* Arguments of a window */
TEST(Drivers, FolderTitleAndCommandInTheWayOfEachTerminal)
{
    const std::vector<std::string> command = {"sh", "-c", "ls"};

    EXPECT_EQ(xscene::terminal::driver_argv(*xscene::terminal::find_driver("gnome-terminal"), "/w", "api", command),
              (std::vector<std::string>{"gnome-terminal", "--working-directory=/w", "--title=api", "--", "sh", "-c", "ls"}));
    EXPECT_EQ(xscene::terminal::driver_argv(*xscene::terminal::find_driver("konsole"), "/w", "api", command),
              (std::vector<std::string>{"konsole", "--workdir", "/w", "-p", "tabtitle=api", "-e", "sh", "-c", "ls"}));
    EXPECT_EQ(xscene::terminal::driver_argv(*xscene::terminal::find_driver("kitty"), "/w", "", command),
              (std::vector<std::string>{"kitty", "--directory", "/w", "sh", "-c", "ls"}));
}

TEST(Drivers, NothingSetIsNothingGiven)
{
    EXPECT_EQ(xscene::terminal::driver_argv(*xscene::terminal::find_driver("foot"), "", "", {}), std::vector<std::string>{"foot"});
}

TEST(Drivers, UnknownName)
{
    EXPECT_EQ(xscene::terminal::find_driver("nothing"), nullptr);
}

/* Command of a pane */
TEST(Drivers, TheShellStaysOpenAfterTheLines)
{
    const std::vector<std::string> command = xscene::terminal::pane_command("/bin/zsh", {"cd x", "make"}, false);

    ASSERT_EQ(command.size(), 4U);
    EXPECT_EQ(command[0], "/bin/zsh");
    EXPECT_EQ(command[3], "cd x\nmake\nexec '/bin/zsh'");
}

TEST(Drivers, TheShellPathIsQuoted)
{
    EXPECT_EQ(xscene::terminal::pane_command("/o'dd/sh", {"ls"}, false).back(), "ls\nexec '/o'\\''dd/sh'");
}

TEST(Drivers, NothingToRunIsNoCommand)
{
    EXPECT_TRUE(xscene::terminal::pane_command("/bin/sh", {}, false).empty());
}

TEST(Drivers, WindowsChainsTheLines)
{
    EXPECT_EQ(xscene::terminal::pane_command("", {"a", "b"}, true), (std::vector<std::string>{"cmd", "/K", "a && b"}));
}

/* Choice */
TEST(Drivers, TheWantedOneFirstThenTheOneOfTheDesktop)
{
    xscene::testing::FakeLauncher launcher;

    launcher.programs = {"konsole", "kitty", "ptyxis"};
    EXPECT_EQ(xscene::terminal::choose_driver({"kitty"}, x::desktop::Compositor::Kde, launcher)->name, "kitty");
    EXPECT_EQ(xscene::terminal::choose_driver({}, x::desktop::Compositor::Kde, launcher)->name, "konsole");
    EXPECT_EQ(xscene::terminal::choose_driver({"foot"}, x::desktop::Compositor::Gnome, launcher)->name, "ptyxis");
}

TEST(Drivers, NoTerminalInstalled)
{
    const xscene::testing::FakeLauncher launcher;

    EXPECT_EQ(xscene::terminal::choose_driver({"kitty"}, x::desktop::Compositor::Unknown, launcher), nullptr);
}
