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
##  @file GlobalRecording.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/macro/GlobalRecording.hpp"
#include "fakes/Fakes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <chrono>

// A recording at a fake desktop, one second between the keys asked apart
struct GlobalBench {
    xscene::testing::FakeCapture capture;
    xscene::testing::FakeDesktop desktop;
    xscene::macro::Recorder recorder{"work.open"};
    std::chrono::steady_clock::time_point time;

    bool poll(void)
    {
        xscene::macro::GlobalRecording recording(this->capture, this->desktop, this->recorder, "ctrl+alt+end", [this] {return this->time;});
        return recording.poll(std::chrono::milliseconds{0});
    }
};

TEST(GlobalRecording, TextShortcutsAndTheWindowTheyGoTo)
{
    GlobalBench bench;

    bench.desktop.focus(bench.desktop.open("editor"));
    bench.capture.keys = {
        {"ControlLeft", "", true}, {"KeyS", "s", true}, {"KeyA", "A", false, false, true}, {"Space", " "}, {"Enter", ""},
        {"Tab", "", false, false, true}, {"Equal", "+", true},
    };
    EXPECT_TRUE(bench.poll());
    EXPECT_EQ(bench.recorder.finish(), (std::vector<std::string>{"window:editor", "ctrl+s", "text:A ", "enter", "shift+tab", "ctrl+plus"}));
}

TEST(GlobalRecording, OurOwnWindowIsLeftOutAndTheStopKeyEndsIt)
{
    GlobalBench bench;

    bench.desktop.focus(bench.desktop.open("xscene"));
    bench.capture.keys = {{"KeyA", "a"}, {"End", "", true, true}, {"KeyB", "b"}};
    EXPECT_FALSE(bench.poll());
    EXPECT_TRUE(bench.recorder.finish().empty());
    EXPECT_EQ(bench.capture.keys.size(), 1U);
}

TEST(GlobalRecording, WithoutCaptureOrAStopKeyItDoesNotStart)
{
    GlobalBench bench;

    EXPECT_THROW(xscene::macro::GlobalRecording(bench.capture, bench.desktop, bench.recorder, "text:stop"), utils::exception::IException);
    bench.capture.usable = false;
    EXPECT_THROW((void)bench.poll(), utils::exception::IException);
}
