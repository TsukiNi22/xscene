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
##  @file SceneStore.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/scene/SceneStore.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

TEST(SceneStore, AMissingFolderHasNoScene)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));

    EXPECT_TRUE(store.names().empty());
    EXPECT_FALSE(store.contains("work"));
}

TEST(SceneStore, WrittenScenesAreListedSorted)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));

    store.write("web", "description = \"b\"\n");
    store.write("api", "description = \"a\"\n");
    EXPECT_EQ(store.names(), (std::vector<std::string>{"api", "web"}));
    EXPECT_EQ(store.content("api"), "description = \"a\"\n");
    EXPECT_EQ(store.load("web").description, "b");
}

TEST(SceneStore, TheFileNameIsTheName)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));

    store.write("work", "name = \"other\"\n");
    EXPECT_EQ(store.load("work").name, "work");
}

TEST(SceneStore, ASavedSceneReadsBack)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));
    xscene::scene::Scene scene;

    scene.name = "work";
    scene.apps.push_back({"org.gnome.Nautilus", {}, {"~/code"}, {}, "", {}});
    store.save("work", scene);
    EXPECT_EQ(store.load("work"), scene);
}

TEST(SceneStore, Remove)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));

    store.write("work", "");
    EXPECT_TRUE(store.remove("work"));
    EXPECT_FALSE(store.remove("work"));
}

TEST(SceneStore, MissingSceneAndBadNameThrow)
{
    const x::testkit::Sandbox sandbox;
    const xscene::scene::SceneStore store(sandbox.path("scenes"));

    EXPECT_THROW((void)store.content("none"), utils::exception::IException);
    EXPECT_THROW((void)store.load("none"), utils::exception::IException);
    EXPECT_THROW((void)store.file("../escape"), utils::exception::IException);
    EXPECT_THROW(store.write("a/b", ""), utils::exception::IException);
}
