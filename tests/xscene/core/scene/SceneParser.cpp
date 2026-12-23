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
##  @file SceneParser.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/scene/SceneParser.hpp"
#include "xscene/core/system/errors.hpp"
#include <gtest/gtest.h>
#include <string>

static x::app::Value value(const std::string& json)
{
    return x::app::Value::parse(json);
}

// Message of the error of a refused scene, "" when it is accepted
static std::string refusal(const std::string& json)
{
    try {
        (void)xscene::scene::parse_scene(value(json));
    } catch (const utils::exception::IException& e) {
        return xscene::system::error_text(e);
    }
    return "";
}

static const char* FULL = R"({
    "name": "project", "description": "work", "close_others": true, "keep": ["org.gnome.Music"],
    "terminal": [{"app": "kitty", "cwd": "~/code", "run": ["make"], "workspace": 2, "geometry": [0, 10, 800, 600],
                  "split": [{"direction": "down", "cwd": "src", "run": ["ls"]}],
                  "tab": [{"title": "logs", "run": ["tail -f log"]}]}],
    "app": [{"id": "org.mozilla.firefox", "urls": ["https://example.org"], "args": ["--new-window"]}],
    "macro": [{"name": "open", "after": "app:org.mozilla.firefox", "keys": ["ctrl+l", "enter"]}]
})";

/* Reading */
TEST(SceneParser, EveryPartIsRead)
{
    const xscene::scene::Scene scene = xscene::scene::parse_scene(value(FULL));

    EXPECT_EQ(scene.name, "project");
    EXPECT_TRUE(scene.closeOthers);
    ASSERT_EQ(scene.terminals.size(), 1U);
    EXPECT_EQ(scene.terminals[0].app, "kitty");
    EXPECT_EQ(scene.terminals[0].main.pane.run, std::vector<std::string>{"make"});
    ASSERT_EQ(scene.terminals[0].main.splits.size(), 1U);
    EXPECT_EQ(scene.terminals[0].main.splits[0].direction, xscene::scene::SplitDirection::Down);
    ASSERT_EQ(scene.terminals[0].tabs.size(), 1U);
    EXPECT_EQ(scene.terminals[0].tabs[0].title, "logs");
    EXPECT_EQ(scene.terminals[0].place.workspace, 2);
    EXPECT_EQ(scene.terminals[0].place.frame, (x::desktop::Rect{0, 10, 800, 600}));
    ASSERT_EQ(scene.apps.size(), 1U);
    EXPECT_EQ(scene.apps[0].args, std::vector<std::string>{"--new-window"});
    ASSERT_EQ(scene.macros.size(), 1U);
    EXPECT_EQ(scene.macros[0].after, "app:org.mozilla.firefox");
}

TEST(SceneParser, AnEmptySceneIsValid)
{
    const xscene::scene::Scene scene = xscene::scene::parse_scene(value("{}"));

    EXPECT_TRUE(scene.terminals.empty());
    EXPECT_TRUE(scene.apps.empty());
    EXPECT_FALSE(scene.closeOthers);
}

/* Errors */
TEST(SceneParser, TheErrorNamesTheKey)
{
    EXPECT_NE(refusal(R"({"app": [{}]})").find("app[0].id"), std::string::npos);
    EXPECT_NE(refusal(R"({"terminal": [{"run": "make"}]})").find("terminal[0].run"), std::string::npos);
    EXPECT_NE(refusal(R"({"terminal": [{"split": [{"direction": "left"}]}]})").find("split[0].direction"), std::string::npos);
    EXPECT_NE(refusal(R"({"terminal": [{"tmux": "a:b"}]})").find("tmux"), std::string::npos);
    EXPECT_NE(refusal(R"({"macro": [{"name": "empty"}]})").find("macro[0].keys"), std::string::npos);
    EXPECT_NE(refusal(R"({"macro": [{"keys": ["ctrl+nothing"]}]})").find("macro[0].keys"), std::string::npos);
}

TEST(SceneParser, WrongTypesAreRefused)
{
    EXPECT_NE(refusal("[]"), "");
    EXPECT_NE(refusal(R"({"name": 3})"), "");
    EXPECT_NE(refusal(R"({"close_others": "yes"})"), "");
    EXPECT_NE(refusal(R"({"keep": [1]})"), "");
    EXPECT_NE(refusal(R"({"terminal": {}})"), "");
    EXPECT_NE(refusal(R"({"terminal": [{"workspace": 0}]})"), "");
    EXPECT_NE(refusal(R"({"terminal": [{"geometry": [0, 0, 0, 100]}]})"), "");
    EXPECT_NE(refusal(R"({"terminal": [{"geometry": [0, 0, 100]}]})"), "");
}

/* Writing */
TEST(SceneParser, AWrittenSceneReadsBack)
{
    const xscene::scene::Scene scene = xscene::scene::parse_scene(value(FULL));
    x::app::Value root = x::app::Value::object();

    xscene::scene::write_scene(scene, root);
    EXPECT_EQ(xscene::scene::parse_scene(root), scene);
}

TEST(SceneParser, OtherKeysAreKeptAndEmptyOnesRemoved)
{
    x::app::Value root = value(R"({"custom": 1, "description": "old", "app": [{"id": "a"}]})");

    xscene::scene::write_scene(xscene::scene::Scene{}, root);
    EXPECT_EQ(root["custom"], 1);
    EXPECT_FALSE(root.contains("description"));
    EXPECT_FALSE(root.contains("app"));
}
