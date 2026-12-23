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
##  @file record.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/macro/Recorder.hpp"
#include "xscene/ui/tty/record.hpp"
#include <x/testkit/term/FakeTerminal.hpp>
#include <x/term/pty/IPty.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <chrono>
#include <string>
#include <vector>
#include <deque>
#include <span>

// A shell which echoes what it is given, and asks a question after a line when told to
class EchoPty final: public x::term::IPty {
    public:
        struct Answer {
            std::string shown;
            bool echo = true; // of what is typed next
        };

        std::deque<Answer> answers; // one per line
        std::string pending;
        std::string written;
        x::term::PtyOptions options;
        bool echo = true;
        bool gone = false;
        bool terminated = false;

        // ------------ Function ---------- //
        void start(const x::term::PtyOptions& wanted) override {this->options = wanted;};

        std::size_t read(std::span<char> out, const std::chrono::milliseconds) override
        {
            if (this->pending.empty()) return this->gone ? x::term::IPty::CLOSED : 0;
            const std::size_t count = std::min(out.size(), this->pending.size());

            (void)std::copy_n(this->pending.begin(), count, out.begin());
            this->pending.erase(0, count);
            return count;
        }

        void write(std::string_view bytes) override
        {
            this->written += bytes;
            for (const char byte: bytes) {
                if (byte != '\r') {
                    if (this->echo) this->pending += byte;
                    continue;
                }
                if (this->answers.empty()) continue;
                this->pending += this->answers.front().shown;
                this->echo = this->answers.front().echo;
                this->answers.pop_front();
            }
        }

        void resize(const x::term::Size) override  {};
        void terminate(void) override              {this->terminated = true;};
        std::optional<int> exitCode(void) override {return std::nullopt;};
        long long pid(void) const override         {return 1;};
};

struct Recording {
    x::testkit::FakeTerminal terminal;
    EchoPty pty;
    xscene::macro::Recorder recorder{"s"};
    std::chrono::steady_clock::time_point time;
    std::chrono::milliseconds pace{0}; // between two looks at the clock

    // ------------ Function ---------- //
    std::vector<std::string> run(const std::vector<std::string>& chunks)
    {
        for (const std::string& chunk: chunks)
            this->terminal.type(chunk);
        xscene::ui::tty::record_terminal(this->terminal, this->pty, this->recorder, {}, [this]() {return this->time += this->pace;});
        return this->recorder.finish();
    }
};

TEST(TerminalRecording, TheLinesTypedAreNoted)
{
    Recording recording;

    EXPECT_EQ(recording.run({"l", "s", "\r", "\x1d"}), (std::vector<std::string>{"text:ls", "enter"}));
    EXPECT_EQ(recording.pty.written, "ls\r");
    EXPECT_EQ(recording.pty.options.environment.at("XSCENE_RECORDING"), "1");
    EXPECT_TRUE(recording.pty.terminated);
    EXPECT_EQ(recording.terminal.left(), 1);
    EXPECT_FALSE(recording.terminal.modes().alternate);
}

TEST(TerminalRecording, APasswordPromptHidesWhatFollows)
{
    Recording recording;
    recording.pty.answers = {{"\r\n[sudo] password for me: ", false}, {"\r\n$ ", true}};

    EXPECT_EQ(recording.run({"sudo ls", "\r", "h", "i", "\r", "w", "\r", "\x1d"}),
        (std::vector<std::string>{"text:sudo ls", "enter", "secret:s.password1", "enter", "text:w", "enter"}));
}

TEST(TerminalRecording, WhatIsNotEchoedIsNotKept)
{
    Recording recording;
    recording.pty.echo = false;

    EXPECT_EQ(recording.run({"a", "b", "\r", "\x1d"}), (std::vector<std::string>{"secret:s.password1", "enter"}));
}

TEST(TerminalRecording, ALineSentAtOnceHadNoTimeToBeEchoed)
{
    Recording recording;
    recording.pty.echo = false;

    EXPECT_EQ(recording.run({"ab\r", "\x1d"}), (std::vector<std::string>{"text:ab", "enter"}));
}

TEST(TerminalRecording, NamedKeysAndCombinations)
{
    Recording recording;
    recording.terminal.type("\x1b[A"); // xstyle: ignore LU-ANSI (input of the test)
    recording.terminal.type("\x03");
    recording.terminal.type("\x1b+");
    recording.terminal.type("\x1b");
    recording.terminal.idle();

    EXPECT_EQ(recording.run({}), (std::vector<std::string>{"up", "ctrl+c", "alt+plus", "escape"}));
}

TEST(TerminalRecording, APauseAfterAKeyIsNoted)
{
    Recording recording;
    recording.pace = std::chrono::milliseconds(2000);

    EXPECT_EQ(recording.run({"a\r", "b", "\x1d"}), (std::vector<std::string>{"text:a", "enter", "wait:2s", "text:b"}));
}

TEST(TerminalRecording, TheEndOfTheShellStops)
{
    Recording recording;
    recording.pty.gone = true;

    EXPECT_TRUE(recording.run({"never read"}).empty());
    EXPECT_EQ(recording.pty.written, "");
    EXPECT_FALSE(recording.pty.terminated);
}

TEST(TerminalRecording, ThePromptsOfAPassword)
{
    EXPECT_TRUE(xscene::ui::tty::asks_secret("Enter passphrase for key '/k': "));
    EXPECT_TRUE(xscene::ui::tty::asks_secret("$ sudo ls\r\n\x1b[1m[sudo] Mot de passe de me :\x1b[0m ")); // xstyle: ignore LU-ANSI (input of the test)
    EXPECT_FALSE(xscene::ui::tty::asks_secret("password: saved\r\n$ "));
    EXPECT_FALSE(xscene::ui::tty::asks_secret("Name: "));
    EXPECT_EQ(xscene::ui::tty::visible_text("\x1b]0;title\x07" "a\x1b[31mb\x1b(B\r\n"), "ab\n"); // xstyle: ignore LU-ANSI (input of the test)
}
