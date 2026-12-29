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
            std::optional<xscene::macro::LineState> state = std::nullopt; // of the terminal, after this line
        };

        std::deque<Answer> answers; // one per line
        std::string pending;
        std::string written;
        x::term::PtyOptions options;
        std::optional<xscene::macro::LineState> state; // nullopt: the system does not tell
        std::size_t hiddenAfter = 0; // bytes given before the echo goes away mid line, 0: never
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
            if (this->hiddenAfter != 0 && this->written.size() >= this->hiddenAfter) this->state = xscene::macro::LineState{false, true};
            for (const char byte: bytes) {
                if (byte != '\r') {
                    if (this->echo) this->pending += byte;
                    continue;
                }
                if (this->answers.empty()) continue;
                this->pending += this->answers.front().shown;
                this->echo = this->answers.front().echo;
                this->state = this->answers.front().state;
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
        xscene::ui::tty::record_terminal(this->terminal, this->pty, this->recorder, {}, [this]() {return this->pty.state;},
            [this]() {return this->time += this->pace;});
        return this->recorder.finish();
    }
};

// The steps of "a", what the terminal answers, then "b"
static std::vector<std::string> around(const std::string& reply)
{
    Recording recording;

    return recording.run({"a", reply, "b", "\x1d"});
}

// Echo off and line by line, as sudo or "read -s" leave their terminal
static constexpr xscene::macro::LineState HIDDEN{false, true};
static constexpr xscene::macro::LineState SHOWN{true, true};
static constexpr xscene::macro::LineState EDITED{false, false}; // a shell editing its own line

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

TEST(TerminalRecording, WhatWasTypedAheadOfAPasswordIsNotKept)
{
    Recording recording;
    recording.pty.hiddenAfter = 2;

    EXPECT_EQ(recording.run({"h", "u", "n", "\r", "\x1d"}), (std::vector<std::string>{"secret:s.password1", "enter"}));
}

// A bracketed paste, as a shell asks for it
static std::string pasted(const std::string& text)
{
    return "\x1b[200~" + text + "\x1b[201~"; // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, WhatIsPastedIsRecordedWhole)
{
    Recording recording;
    std::string text = "é € 👨‍👩‍👧 e\u0301 \"quoted\" \\ ";
    while (text.size() < 100'000) text += "all of it, ";

    EXPECT_EQ(recording.run({pasted(text), "\r", "\x1d"}), (std::vector<std::string>{"text:" + text, "enter"}));
    EXPECT_EQ(recording.pty.written, pasted(text) + "\r");
}

TEST(TerminalRecording, APasteCutAtEveryByteStaysWhole)
{
    const std::string bytes = pasted("é€😀") + "é€😀";

    for (std::size_t at = 1; at < bytes.size(); ++at) {
        Recording recording;

        EXPECT_EQ(recording.run({bytes.substr(0, at), bytes.substr(at), "\x1d"}), (std::vector<std::string>{"text:é€😀é€😀"})) << at;
    }
}

TEST(TerminalRecording, TheLinesOfAPasteAreLines)
{
    Recording recording;

    EXPECT_EQ(recording.run({pasted("a\rb\r\nc\td\n"), "\x1d"}),
        (std::vector<std::string>{"text:a", "enter", "text:b", "enter", "text:c", "tab", "text:d", "enter"}));
}

TEST(TerminalRecording, APastedPasswordIsNotKept)
{
    Recording recording;
    recording.pty.answers = {{"\r\nPassword: ", false}};

    EXPECT_EQ(recording.run({"su", "\r", pasted("hunter2"), "\r", "\x1d"}),
        (std::vector<std::string>{"text:su", "enter", "secret:s.password1", "enter"}));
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

TEST(TerminalRecording, TheEchoFlagOfTheTerminalHidesWhatIsTyped)
{
    Recording recording;
    recording.pty.answers = {{"\r\nPIN: ", false, HIDDEN}, {"\r\n$ ", true, EDITED}};

    EXPECT_EQ(recording.run({"unlock", "\r", "1234\r", "w", "\r", "\x1d"}),
        (std::vector<std::string>{"text:unlock", "enter", "secret:s.password1", "enter", "text:w", "enter"}));
}

TEST(TerminalRecording, TheEchoFlagCountsBeforeWhatTheShellShows)
{
    Recording recording; // echoes, and asks nothing: only the flag says it is a secret
    recording.pty.state = HIDDEN;

    EXPECT_EQ(recording.run({"ab\r", "\x1d"}), (std::vector<std::string>{"secret:s.password1", "enter"}));
}

TEST(TerminalRecording, ALineEditedByItsProgramIsNotASecret)
{
    Recording recording;
    recording.pty.state = EDITED;

    EXPECT_EQ(recording.run({"ls", "\r", "\x1d"}), (std::vector<std::string>{"text:ls", "enter"}));
    EXPECT_FALSE(SHOWN.secret());
    EXPECT_TRUE(HIDDEN.secret());
}

TEST(TerminalRecording, DeviceAttributesAreNotSteps)
{
    EXPECT_EQ(around("\x1b[?62;22c"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
    EXPECT_EQ(around("\x1b[>1;4000;0c"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, ACursorPositionIsNotAStep)
{
    EXPECT_EQ(around("\x1b[24;80R"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
    EXPECT_EQ(around("\x1b[1;40R"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, TheFirstLineIsF3UnlessThePositionWasAsked)
{
    Recording typed;
    Recording asked;
    asked.pty.answers = {{"\x1b[6n", true}}; // xstyle: ignore LU-ANSI (input of the test)

    EXPECT_EQ(typed.run({"\x1b[1;5R", "\x1d"}), (std::vector<std::string>{"ctrl+f3"})); // xstyle: ignore LU-ANSI (input of the test)
    EXPECT_EQ(asked.run({"a\r", "\x1b[1;5R", "b", "\x1d"}), (std::vector<std::string>{"text:a", "enter", "text:b"})); // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, AQuestionCutBetweenTwoReadsIsHeard)
{
    Recording recording;
    recording.pty.answers = {{"\x1b[6", false}, {"n", true}}; // xstyle: ignore LU-ANSI (input of the test)

    EXPECT_EQ(recording.run({"a\r", "c\r", "\x1b[1;5R", "b", "\x1d"}), // xstyle: ignore LU-ANSI (input of the test)
        (std::vector<std::string>{"text:a", "enter", "text:c", "enter", "text:b"}));
}

TEST(TerminalRecording, AnAnswerWaitsForItsEnd)
{
    Recording recording;
    recording.terminal.type("\x1b]11;rgb:ff");
    recording.terminal.idle();
    recording.terminal.type("ff/ffff/ffff");
    recording.terminal.idle();
    recording.terminal.type("\x1b"); // alone in its read, but not the Escape key
    recording.terminal.idle();

    EXPECT_TRUE(recording.run({"\\", "\x1d"}).empty());
}

TEST(TerminalRecording, AColourIsNotAStep)
{
    Recording recording;

    EXPECT_EQ(around("\x1b]11;rgb:1e1e/1e1e/1e1e\x07"), (std::vector<std::string>{"text:ab"}));
    // Cut between two reads, ended by "ESC \"
    EXPECT_EQ(recording.run({"a", "\x1b]10;rgb:ff", "ff/ffff/ffff\x1b", "\\", "b", "\x1d"}), (std::vector<std::string>{"text:ab"}));
    EXPECT_EQ(recording.pty.written, "a\x1b]10;rgb:ffff/ffff/ffff\x1b\\b");
}

TEST(TerminalRecording, ADeviceControlStringIsNotAStep)
{
    EXPECT_EQ(around("\x1bP1$r0m\x1b\\"), (std::vector<std::string>{"text:ab"}));
}

TEST(TerminalRecording, AFocusChangeIsNotAStep)
{
    EXPECT_EQ(around("\x1b[I\x1b[O"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, AMouseReportIsNotAStep)
{
    EXPECT_EQ(around("\x1b[<0;10;5M\x1b[<0;10;5m"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
    EXPECT_EQ(around("\x1b[M !!"), (std::vector<std::string>{"text:ab"})); // xstyle: ignore LU-ANSI (input of the test)
}

TEST(TerminalRecording, AnAltKeyWhichStartsLikeAReplyIsKept)
{
    Recording alone;
    Recording followed;

    alone.terminal.type("\x1b]");
    for (int i = 0; i < 30; ++i)
        alone.terminal.idle();

    EXPECT_EQ(alone.run({}), (std::vector<std::string>{"alt+]"}));
    EXPECT_EQ(followed.run({"\x1b]", "1", "\r", "\x1d"}), (std::vector<std::string>{"alt+]", "text:1", "enter"}));
}
