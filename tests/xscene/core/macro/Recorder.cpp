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
##  @file Recorder.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/macro/Recorder.hpp"
#include "xscene/core/macro/Step.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>

TEST(Recorder, TextAndKeysBecomeSteps)
{
    xscene::macro::Recorder recorder("work");

    recorder.text("l");
    recorder.text("s");
    recorder.key("enter");
    recorder.key("ctrl+l");
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"text:ls", "enter", "ctrl+l"}));
    EXPECT_EQ(recorder.size(), 0u);
}

TEST(Recorder, ACorrectedCharacterIsNotReplayed)
{
    xscene::macro::Recorder recorder("work");

    recorder.text("é");
    recorder.text("x");
    recorder.key("backspace");
    recorder.key("backspace");
    recorder.text("a");
    recorder.key("enter");
    recorder.key("backspace"); // nothing typed: the key itself
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"text:a", "enter", "backspace"}));
}

TEST(Recorder, PausesOnlyAfterAKeyAndNeverAtTheEnds)
{
    xscene::macro::Recorder recorder("work");

    recorder.pause(std::chrono::milliseconds(5000)); // before anything
    recorder.text("a");
    recorder.pause(std::chrono::milliseconds(5000)); // inside a text
    recorder.key("enter");
    recorder.pause(std::chrono::milliseconds(200)); // the pace of a person
    recorder.pause(std::chrono::milliseconds(1500));
    recorder.text("b");
    recorder.key("enter");
    recorder.pause(std::chrono::milliseconds(600000));
    recorder.text("c");
    recorder.key("enter");
    recorder.pause(std::chrono::milliseconds(5000)); // nothing after it
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"text:a", "enter", "wait:2s", "text:b", "enter", "wait:30s", "text:c", "enter"}));
}

TEST(Recorder, TheApplicationIsNamedWhenItChanges)
{
    xscene::macro::Recorder recorder("work");

    recorder.window("firefox");
    recorder.key("ctrl+t");
    recorder.window("firefox");
    recorder.window("");
    recorder.text("a");
    recorder.window("kitty");
    recorder.key("enter");
    recorder.window("code"); // nothing typed in it
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"window:firefox", "ctrl+t", "text:a", "window:kitty", "enter"}));
}

TEST(Recorder, ASecretIsNeverKept)
{
    xscene::macro::Recorder recorder("my scene.login");

    recorder.text("user");
    recorder.conceal();
    recorder.text("hunter2");
    recorder.key("backspace");
    recorder.key("tab");
    recorder.text("x");
    recorder.drop();
    recorder.text("y");
    const std::vector<std::string> steps = recorder.finish();

    EXPECT_EQ(steps, (std::vector<std::string>{"text:user", "secret:my_scene.login.password1", "tab", "secret:my_scene.login.password2"}));
    for (const std::string& step: steps)
        EXPECT_NO_THROW((void)xscene::macro::parse_step(step));
}

TEST(Recorder, APromptGivenUpHasNoSecret)
{
    xscene::macro::Recorder recorder("--");

    recorder.conceal();
    recorder.key("ctrl+c");
    EXPECT_FALSE(recorder.concealing());
    recorder.conceal();
    recorder.key("enter"); // empty
    recorder.conceal();
    recorder.text("a");
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"ctrl+c", "enter", "secret:macro.password1"}));
}

TEST(Recorder, ASecretAskedForStaysHiddenInTheNextWindow)
{
    xscene::macro::Recorder recorder("work");

    recorder.conceal();
    recorder.window("kitty");
    recorder.text("hunter2");
    recorder.key("enter");
    EXPECT_EQ(recorder.finish(), (std::vector<std::string>{"window:kitty", "secret:work.password1", "enter"}));
}
