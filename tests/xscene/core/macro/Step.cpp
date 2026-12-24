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
##  @file Step.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/macro/Step.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>

TEST(Step, TheWordsOfAStep)
{
    EXPECT_EQ(xscene::macro::parse_step("text:ls -la").kind, xscene::macro::StepKind::Text);
    EXPECT_EQ(xscene::macro::parse_step("text:a: b").value, "a: b");
    EXPECT_EQ(xscene::macro::parse_step("window:Firefox").kind, xscene::macro::StepKind::Window);
    EXPECT_EQ(xscene::macro::parse_step("run:make -j2").value, "make -j2");
    EXPECT_EQ(xscene::macro::parse_step("secret:mail.work").kind, xscene::macro::StepKind::Secret);
    EXPECT_EQ(xscene::macro::parse_step("wait:500ms").wait, std::chrono::milliseconds(500));
    EXPECT_EQ(xscene::macro::parse_step("wait:2s").wait, std::chrono::milliseconds(2000));
}

TEST(Step, KeysAndCombinations)
{
    EXPECT_EQ(xscene::macro::parse_step("enter").keys, std::vector<std::string>{"enter"});
    EXPECT_EQ(xscene::macro::parse_step("Ctrl+Shift+T").keys, (std::vector<std::string>{"ctrl", "shift", "t"}));
    EXPECT_EQ(xscene::macro::parse_step("ctrl+plus").keys, (std::vector<std::string>{"ctrl", "+"}));
    EXPECT_EQ(xscene::macro::parse_step("alt+f4").keys, (std::vector<std::string>{"alt", "f4"}));
}

TEST(Step, ANamedKeyHasACodeACharacterHasNot)
{
    EXPECT_NE(xscene::macro::key_code("ctrl"), "");
    EXPECT_EQ(xscene::macro::key_code("f5"), "F5");
    EXPECT_EQ(xscene::macro::key_code("f25"), "");
    EXPECT_EQ(xscene::macro::key_code("a"), "");
}

TEST(Step, WhatCannotBeReadIsRefused)
{
    for (const char* step: {"", "text:", "wait:abc", "wait:0s", "wait:601s", "wait:2m", "secret:-x", "secret:a b", "ctrl+nothing", "ctrl+", "typing"})
        EXPECT_THROW((void)xscene::macro::parse_step(step), utils::exception::IException) << step;
}

TEST(Step, TheNameOfACodeIsTheOneWritten)
{
    EXPECT_EQ(xscene::macro::key_name("Enter"), "enter");
    EXPECT_EQ(xscene::macro::key_name("Escape"), "escape");
    EXPECT_EQ(xscene::macro::key_name("F12"), "f12");
    EXPECT_EQ(xscene::macro::key_name("F25"), "");
    EXPECT_EQ(xscene::macro::key_name("KeyA"), "");
}

TEST(Step, TheHintOfASecretSaysHowOrThatItCannot)
{
    EXPECT_EQ(xscene::macro::secret_hint("mail", false), "store its secret: secret-tool store --label=xscene xscene mail");
    EXPECT_EQ(xscene::macro::secret_hint("mail", true), "secret:mail is not played on Windows: no keyring is read there");
}
