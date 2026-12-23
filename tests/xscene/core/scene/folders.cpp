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
##  @file folders.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/scene/folders.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>

TEST(Folders, EmptyIsTheParent)
{
    EXPECT_EQ(xscene::scene::resolve_folder("", "/base"), "/base");
}

TEST(Folders, RelativeIsUnderTheParent)
{
    EXPECT_EQ(xscene::scene::resolve_folder("src/../doc", "/base"), "/base/doc");
    EXPECT_EQ(xscene::scene::resolve_folder("/srv", "/base"), "/srv");
}

TEST(Folders, TildeIsTheHome)
{
    const x::testkit::Sandbox sandbox; // its HOME is its "home" folder

    EXPECT_EQ(xscene::scene::resolve_folder("~/code", "/base"), sandbox.path("home/code"));
}
