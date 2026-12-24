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
##  @file Player.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/macro/Player.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <cstdint>
#include <chrono>
#include <string>
#include <vector>

// A player over the fake system, one second waited for a window
struct PlayerBench {
    xscene::testing::FakeDesktop desktop;
    xscene::testing::FakeKeyboard keyboard;
    xscene::testing::FakeLauncher launcher;
    xscene::macro::Player player{
        {desktop, keyboard, launcher, [](const std::chrono::milliseconds) {}},
        {std::chrono::seconds(1), "/bin/sh", false},
    };

    xscene::apply::ItemReport play(const std::vector<std::string>& keys, const std::optional<std::uint64_t> window) {return this->player.play({"test", "", keys}, window);};
};

static bool holds(const xscene::apply::ItemReport& report, const std::string& text)
{
    return report.detail.find(text) != std::string::npos;
}

TEST(Player, TypedAndPressedInItsWindow)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");

    const xscene::apply::ItemReport report = bench.play({"ctrl+l", "text:hello", "enter"}, window);
    EXPECT_EQ(report.status, xscene::apply::ItemStatus::Done) << report.detail;
    EXPECT_EQ(report.label, "macro test");
    EXPECT_EQ(bench.keyboard.pressed, (std::vector<std::vector<std::string>>{{"ctrl", "l"}, {"enter"}}));
    EXPECT_EQ(bench.keyboard.typed, std::vector<std::string>{"hello"});
}

TEST(Player, NothingIsTypedWithoutAWindow)
{
    PlayerBench bench;

    const xscene::apply::ItemReport report = bench.play({"text:hello"}, std::nullopt);
    EXPECT_EQ(report.status, xscene::apply::ItemStatus::Failed);
    EXPECT_TRUE(holds(report, "window:")) << report.detail;
    EXPECT_TRUE(bench.keyboard.typed.empty());

    EXPECT_EQ(bench.play({"window:missing", "enter"}, std::nullopt).status, xscene::apply::ItemStatus::Failed);
    (void)bench.desktop.open("editor");
    EXPECT_EQ(bench.play({"window:editor", "enter"}, std::nullopt).status, xscene::apply::ItemStatus::Done);
}

TEST(Player, StopsWhenTheFocusLeaves)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");
    const std::uint64_t other = bench.desktop.open("browser");

    bench.keyboard.onSend = [&bench, other](void) {bench.desktop.focus(other);};
    const xscene::apply::ItemReport report = bench.play({"enter", "enter"}, window);
    EXPECT_TRUE(holds(report, "the focus changed")) << report.detail;
    EXPECT_EQ(bench.keyboard.pressed.size(), 1U);

    // A long text is checked between its parts
    EXPECT_EQ(bench.play({"text:" + std::string(40, 'a')}, window).status, xscene::apply::ItemStatus::Failed);
    EXPECT_EQ(bench.keyboard.typed.size(), 1U);
}

TEST(Player, AWindowWhichDoesNotTakeTheFocusGetsNothing)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");

    bench.desktop.activates = false;
    EXPECT_EQ(bench.play({"enter"}, window).status, xscene::apply::ItemStatus::Failed);
    EXPECT_TRUE(bench.keyboard.pressed.empty());
}

TEST(Player, ACharacterIsNeverCut)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");
    std::string text;
    std::string typed;

    for (int i = 0; i < 20; ++i)
        text += "é";
    EXPECT_EQ(bench.play({"text:" + text}, window).status, xscene::apply::ItemStatus::Done);
    for (const std::string& part: bench.keyboard.typed) {
        EXPECT_EQ(part.size() % 2, 0U);
        typed += part;
    }
    EXPECT_EQ(typed, text);
}

TEST(Player, RunStartsTheShellWithoutAWindow)
{
    PlayerBench bench;

    EXPECT_EQ(bench.play({"run:make"}, std::nullopt).status, xscene::apply::ItemStatus::Done);
    ASSERT_EQ(bench.launcher.started.size(), 1U);
    EXPECT_EQ(bench.launcher.started[0].argv, (std::vector<std::string>{"/bin/sh", "-c", "make"}));
}

TEST(Player, ASecretComesFromTheKeyringAndIsNeverShown)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");

    bench.launcher.onRun = [](const xscene::system::Launch&) {return xscene::system::RunResult{0, "hunter2\n"};};
    const xscene::apply::ItemReport report = bench.play({"secret:mail"}, window);
    EXPECT_EQ(report.status, xscene::apply::ItemStatus::Done) << report.detail;
    EXPECT_EQ(bench.keyboard.typed, std::vector<std::string>{"hunter2"});
    EXPECT_FALSE(holds(report, "hunter2"));
    ASSERT_EQ(bench.launcher.ran.size(), 1U);
    EXPECT_EQ(bench.launcher.ran[0].argv, (std::vector<std::string>{"secret-tool", "lookup", "xscene", "mail"}));

    bench.launcher.onRun = [](const xscene::system::Launch&) {return xscene::system::RunResult{1, ""};};
    EXPECT_TRUE(holds(bench.play({"secret:mail"}, window), "no secret"));
    EXPECT_EQ(bench.keyboard.typed.size(), 1U);
}

TEST(Player, ASecretIsRefusedOnWindows)
{
    PlayerBench bench;
    xscene::macro::Player player{
        {bench.desktop, bench.keyboard, bench.launcher, [](const std::chrono::milliseconds) {}},
        {std::chrono::seconds(1), "/bin/sh", true},
    };
    const std::uint64_t window = bench.desktop.open("editor");

    const xscene::apply::ItemReport report = player.play({"test", "", {"secret:mail"}}, window);
    EXPECT_EQ(report.status, xscene::apply::ItemStatus::Failed);
    EXPECT_TRUE(holds(report, "not played on Windows")) << report.detail;
    EXPECT_TRUE(bench.launcher.ran.empty());
    EXPECT_TRUE(bench.keyboard.typed.empty());
}

TEST(Player, WithoutAKeyboardTheStepSaysWhy)
{
    PlayerBench bench;
    const std::uint64_t window = bench.desktop.open("editor");

    bench.keyboard.usable = false;
    EXPECT_TRUE(holds(bench.play({"enter"}, window), "no keyboard"));
}
