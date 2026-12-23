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
##  @file Trust.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/scene/Trust.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>

TEST(Trust, NothingIsApprovedAtFirst)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::Trust trust(sandbox.path("approved"));

    EXPECT_FALSE(trust.approved("work", ""));
    EXPECT_FALSE(trust.previous("work").has_value());
}

TEST(Trust, OnlyTheSameContentStaysApproved)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::Trust trust(sandbox.path("approved"));

    trust.approve("work", "a = 1\n");
    EXPECT_TRUE(trust.approved("work", "a = 1\n"));
    EXPECT_FALSE(trust.approved("work", "a = 2\n"));
    EXPECT_FALSE(trust.approved("other", "a = 1\n"));
    EXPECT_EQ(trust.previous("work"), "a = 1\n");
}

TEST(Trust, ForgetRemovesTheApproval)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::Trust trust(sandbox.path("approved"));

    trust.approve("work", "x");
    trust.forget("work");
    EXPECT_FALSE(trust.approved("work", "x"));
    EXPECT_NO_THROW(trust.forget("work"));
}
