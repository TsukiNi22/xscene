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
##  @file matcher.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/app/matcher.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xscene::system::Window window(const std::uint64_t id, const std::string& app, const long long pid = 0, const std::string& title = "")
{
    return {id, app, title, pid, {}, 0, false};
}

TEST(Matcher, SameApplication)
{
    EXPECT_TRUE(xscene::app::same_app("Firefox", {"firefox"}));
    EXPECT_TRUE(xscene::app::same_app("org.gnome.Nautilus", {"nautilus"}));
    EXPECT_TRUE(xscene::app::same_app("nautilus", {"org.gnome.Nautilus"}));
    EXPECT_FALSE(xscene::app::same_app("firefox", {"", "fire"}));
    EXPECT_FALSE(xscene::app::same_app("", {""}));
}

TEST(Matcher, ThePidWins)
{
    const std::vector<xscene::system::Window> windows = {window(1, "kitty"), window(2, "other", 42)};

    EXPECT_EQ(xscene::app::find_window(windows, {{"kitty"}, {42}, ""}, {})->id, 2U);
}

TEST(Matcher, ThenTheTitleThenTheApplication)
{
    const std::vector<xscene::system::Window> windows = {window(1, "kitty", 0, "one"), window(2, "kitty", 0, "api - two")};

    EXPECT_EQ(xscene::app::find_window(windows, {{"kitty"}, {}, "api"}, {})->id, 2U);
    EXPECT_EQ(xscene::app::find_window(windows, {{"kitty"}, {}, "absent"}, {})->id, 1U);
}

TEST(Matcher, ATakenWindowIsNeverGivenTwice)
{
    const std::vector<xscene::system::Window> windows = {window(1, "kitty", 42)};

    EXPECT_FALSE(xscene::app::find_window(windows, {{"kitty"}, {42}, ""}, {1}).has_value());
}
