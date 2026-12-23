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
##  @file Session.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/apply/Session.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>

static xscene::scene::Scene open_editor(void)
{
    xscene::scene::Scene scene;
    xscene::scene::App app;

    scene.name = "auto";
    app.id = "editor";
    scene.apps.push_back(app);
    return scene;
}

TEST(Session, WhatWasOpenBeforeARestartIsSetAside)
{
    const x::testkit::Sandbox sandbox;
    const xscene::apply::Session session(sandbox.path("session"));

    EXPECT_FALSE(session.save({}, "one")); // nothing open
    EXPECT_TRUE(session.save(open_editor(), "one"));
    EXPECT_FALSE(session.previous("one").has_value());
    EXPECT_FALSE(session.previous("").has_value()); // unknown start: nothing moved
    ASSERT_TRUE(session.previous("two").has_value());
    EXPECT_EQ(session.previous("two")->apps.at(0).id, "editor");

    session.forget();
    EXPECT_FALSE(session.previous("two").has_value());
}

TEST(Session, ADismissedOneIsNotOfferedButStays)
{
    const x::testkit::Sandbox sandbox;
    const xscene::apply::Session session(sandbox.path("session"));

    session.dismiss(); // nothing to dismiss
    EXPECT_FALSE(session.dismissed());
    (void)session.save(open_editor(), "one");
    (void)session.previous("two");
    session.dismiss();
    EXPECT_TRUE(session.dismissed());
    EXPECT_TRUE(session.previous("two").has_value());

    // The next start brings another one to offer
    (void)session.save(open_editor(), "two");
    EXPECT_TRUE(session.previous("three").has_value());
    EXPECT_FALSE(session.dismissed());
}
