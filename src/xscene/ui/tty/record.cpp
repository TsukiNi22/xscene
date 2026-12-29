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
#define _IOManip
#include <utils/utils.hpp>
#include "xscene/ui/tty/record.hpp"
#include <x/term/tui/input/KeyParser.hpp>
#include <x/term/tui/input/Key.hpp>
#include <x/term/text/unicode.hpp>
#include <string_view>
#include <algorithm>
#include <optional>
#include <cstddef>
#include <variant>
#include <cctype>
#include <string>
#include <vector>
#include <chrono>
#include <array>

static constexpr char STOP = '\x1d'; // Ctrl+]
static constexpr std::size_t KEPT = 4096; // bytes of output looked at
static constexpr std::chrono::milliseconds TICK{10}; // waited for the shell, then for the keys
static constexpr std::size_t REPLY_TICKS = 25; // without a key before an unfinished sequence is taken as typed
static constexpr std::string_view POSITION_ASKED = "\x1b[6n"; // xstyle: ignore LU-ANSI (searched, not written)
static constexpr const char* TITLE = "\x1b]0;REC - Ctrl+] stops the recording\x07";
static constexpr std::array<std::string_view, 5> PROMPTS = {"password", "passphrase", "mot de passe", "passwort", "passcode"};

// Bytes of the escape sequence at the start of the text, the whole text when it is not finished
_nodiscard static std::size_t sequence(std::string_view text)
{
    if (text.size() < 2) return text.size();
    if (text[1] == '[') {
        for (std::size_t i = 2; i < text.size(); ++i)
            if (text[i] >= '@' && text[i] <= '~') return i + 1;
        return text.size();
    }
    if (text[1] == ']' || text[1] == 'P' || text[1] == '_' || text[1] == '^') {
        for (std::size_t i = 2; i < text.size(); ++i) {
            if (text[i] == '\a') return i + 1;
            if (text[i] == '\x1b' && i + 1 < text.size() && text[i + 1] == '\\') return i + 2;
        }
        return text.size();
    }
    std::size_t end = 1;
    while (end < text.size() && text[end] >= ' ' && text[end] <= '/') ++end; // "ESC ( B"
    return std::min(end + 1, text.size());
}

_nodiscard std::string xscene::ui::tty::visible_text(std::string_view output)
{
    std::string text;

    for (std::size_t i = 0; i < output.size();) {
        const unsigned char byte = static_cast<unsigned char>(output[i]);
        if (byte == 0x1B) {
            i += sequence(output.substr(i));
            continue;
        }
        if (byte == '\n' || (byte >= 0x20 && byte != 0x7F)) text += output[i];
        ++i;
    }
    return text;
}

_nodiscard bool xscene::ui::tty::asks_secret(std::string_view output)
{
    std::string line = xscene::ui::tty::visible_text(output);

    while (!line.empty() && line.back() == ' ') line.pop_back();
    line.erase(0, line.find_last_of('\n') + 1);
    if (!line.ends_with(':')) return false;
    std::ranges::transform(line, line.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
    return std::ranges::any_of(PROMPTS, [&line](std::string_view word) {return line.find(word) != std::string::npos;});
}

// The name of a key for a step of a macro
_nodiscard static std::string step_name(const x::term::Key& key)
{
    std::string name = x::term::key_name(key);

    // '+' joins the keys of a combination
    if (key.code == x::term::KeyCode::Char && key.ch == U'+') name.replace(name.size() - 1, 1, "plus");
    return name;
}

// What the recording knows of the shell and of what is typed in it
class Relay {
    private:
        x::term::ITerminal& _terminal;
        x::term::IPty& _pty;
        xscene::macro::Recorder& _recorder;
        const xscene::macro::LineStateSource& _lineState;
        const xscene::macro::Clock& _now;
        x::term::KeyParser _parser;
        std::string _output; // the last bytes of the shell
        std::string _echo; // what it wrote since the typing of a line started
        std::chrono::steady_clock::time_point _last; // key typed
        std::size_t _reads = 0; // of the keyboard which gave characters to this line
        std::size_t _waited = 0; // ticks without a key while a sequence is not finished
        bool _escape = false; // ESC came alone: the Escape key
        bool _retitle = true;
        bool _started = false; // a key was typed

        // ------------ Function ---------- //
        // The position of the cursor asked by the shell: its answer may read like F3 with a modifier
        inline void questions_(std::string_view bytes)
        {
            // A question may be cut between two reads
            std::string seen = this->_output.substr(this->_output.size() - std::min(this->_output.size(), POSITION_ASKED.size() - 1));
            seen += bytes;
            for (std::size_t at = seen.find(POSITION_ASKED); at != std::string::npos; at = seen.find(POSITION_ASKED, at + 1))
                this->_parser.expectPosition();
        }

        // A full screen application is shown: what it does not echo is not a password
        _nodiscard inline bool full_screen_(void) const
        {
            const std::size_t on = this->_output.rfind("\x1b[?1049h"); // xstyle: ignore LU-ANSI (searched, not written)
            const std::size_t off = this->_output.rfind("\x1b[?1049l"); // xstyle: ignore LU-ANSI (searched, not written)
            return on != std::string::npos && (off == std::string::npos || on > off);
        }

        // The flags of the terminal: the program reads a line and does not show it
        _nodiscard inline bool hidden_(void) const
        {
            const std::optional<xscene::macro::LineState> state = this->_lineState ? this->_lineState() : std::nullopt;
            return state.has_value() && state->secret();
        }

        // The flags first, then the wording of the prompt for what they do not tell (ssh, sudo -S, Windows)
        void character_(const char32_t c, const bool hidden)
        {
            std::string text;

            // The echo gone in the middle of a line: what was typed ahead of it is a part of the secret
            if (hidden) this->_recorder.drop();
            else if (this->_reads == 0 && xscene::ui::tty::asks_secret(this->_output)) this->_recorder.conceal();
            x::term::encode_utf8(c, text);
            this->_recorder.text(text);
        }

        void key_(const x::term::Key& key, const bool hidden)
        {
            if (key.code == x::term::KeyCode::None) return;
            if (key.code == x::term::KeyCode::Char && !key.ctrl && !key.alt) return this->character_(key.ch, hidden);
            // A line the terminal hides, or typed over several reads of which nothing came back
            if (key.code == x::term::KeyCode::Enter
                && (hidden || (this->_reads >= 2 && !this->full_screen_() && xscene::ui::tty::visible_text(this->_echo).empty())))
                this->_recorder.drop();
            this->_recorder.key(step_name(key));
        }
        // A pasted run of characters: hidden or concealed as typed ones are, the prompt looked at once
        void run_(std::string& run, const bool hidden)
        {
            if (run.empty()) return;
            if (hidden) this->_recorder.drop();
            else if (this->_reads == 0 && xscene::ui::tty::asks_secret(this->_output)) this->_recorder.conceal();
            this->_recorder.text(run);
            run.clear();
        }
        // What is pasted is recorded as what is typed, its lines and tabs are keys. True: it ends a line
        bool paste_(std::string_view pasted, const bool hidden)
        {
            std::string run;
            bool line = false;
            for (std::size_t i = 0; i < pasted.size();) {
                const char32_t c = x::term::decode_utf8(pasted, i); // a broken byte is not kept as it is: the file stays UTF-8
                if (c == U'\r' || c == U'\n' || c == U'\t') {
                    this->run_(run, hidden);
                    if (c == U'\r' && i < pasted.size() && pasted[i] == '\n') ++i;
                    this->key_({.code = c == U'\t' ? x::term::KeyCode::Tab : x::term::KeyCode::Enter}, hidden);
                    line = line || c != U'\t';
                } else if (c >= 0x20 && (c < 0x7F || c > 0x9F)) {
                    x::term::encode_utf8(c, run);
                }
            }
            this->run_(run, hidden);
            return line;
        }
    public:
        // ---------- Pre-Function -------- //
        bool output(void); // false: the shell is gone
        void events(const std::vector<x::term::Event>& events, const bool hidden);
        void idle(void); // no key this tick
        bool input(std::string_view bytes); // false: the stop key

        // ---------- Constructor --------- //
        Relay(x::term::ITerminal& terminal, x::term::IPty& pty, xscene::macro::Recorder& recorder, const xscene::macro::LineStateSource& lineState,
            const xscene::macro::Clock& now)
        : _terminal{terminal}, _pty{pty}, _recorder{recorder}, _lineState{lineState}, _now{now}, _last{now()} { /* Nothing */ };
};

bool Relay::output(void)
{
    std::array<char, KEPT> buffer{};
    const std::size_t count = this->_pty.read(buffer, TICK);

    if (count == x::term::IPty::CLOSED) return false;
    if (count == 0) {
        // Between two outputs: a title written inside a sequence of the shell would break it
        if (this->_retitle) this->_terminal.write(TITLE);
        this->_retitle = false;
        return true;
    }
    const std::string_view bytes(buffer.data(), count);
    this->_terminal.write(bytes);
    this->questions_(bytes);
    this->_output += bytes;
    if (this->_output.size() > KEPT) this->_output.erase(0, this->_output.size() - KEPT);
    if (this->_reads != 0 && this->_echo.size() < KEPT) this->_echo += bytes;
    this->_retitle = true;
    return true;
}

void Relay::events(const std::vector<x::term::Event>& events, const bool hidden)
{
    bool characters = false;
    bool line = false; // ended

    for (const x::term::Event& event: events) {
        const x::term::Key* key = std::get_if<x::term::Key>(&event);
        const x::term::Paste* paste = std::get_if<x::term::Paste>(&event);
        if (key == nullptr && paste == nullptr) continue;
        if (this->_started) this->_recorder.pause(std::chrono::duration_cast<std::chrono::milliseconds>(this->_now() - this->_last));
        this->_started = true;
        this->_last = this->_now();
        if (paste != nullptr) {
            line = this->paste_(paste->text, hidden) || line;
            characters = true;
            continue;
        }
        this->key_(*key, hidden);
        if (key->code == x::term::KeyCode::Char && !key->ctrl && !key->alt) characters = true;
        if (key->code == x::term::KeyCode::Enter) line = true;
    }
    if (line) {
        this->_reads = 0;
        this->_echo.clear();
    } else if (characters) {
        ++this->_reads;
    }
}

bool Relay::input(std::string_view bytes)
{
    const std::size_t stop = bytes.find(STOP);
    const std::string_view kept = bytes.substr(0, stop);

    if (!kept.empty()) {
        // Read before the shell gets the keys: a program shows again as soon as it has its line
        const bool hidden = this->hidden_();
        this->_pty.write(kept);
        this->_waited = 0;
        // With something pending, it ends an answer of the terminal ("ESC \")
        this->_escape = kept == "\x1b" && !this->_parser.pending();
        // The shell gets everything, the parser keeps the answers of the terminal out of the keys
        this->events(this->_parser.feed(kept), hidden);
    }
    return stop == std::string_view::npos;
}

void Relay::idle(void)
{
    if (!this->_parser.pending()) return;
    // A lone ESC is the Escape key at once, the start of a longer sequence gets more time
    if (!this->_escape && ++this->_waited < REPLY_TICKS) return;

    const std::vector<x::term::Event> typed = this->_parser.flush();
    if (!typed.empty()) this->events(typed, this->hidden_());
}

void xscene::ui::tty::record_terminal(x::term::ITerminal& terminal, x::term::IPty& pty, xscene::macro::Recorder& recorder, x::term::PtyOptions shell,
    const xscene::macro::LineStateSource& lineState, const xscene::macro::Clock& now)
{
    // The terminal is given back whatever happens
    struct Raw {
        x::term::ITerminal& terminal;
        ~Raw() {this->terminal.leave();};
    };
    std::array<char, KEPT> keys{};
    x::term::Size size;
    bool ended = false;

    terminal.enter({false, false, false, false});
    const Raw raw{terminal};
    terminal.write(utils::iomanip::show_cur() + utils::iomanip::color(utils::iomanip::Color::Red) + "● REC" + utils::iomanip::reset()
        + "  what you type is recorded, Ctrl+] stops\r\n");
    size = terminal.size();
    shell.size = size;
    shell.environment["XSCENE_RECORDING"] = "1";
    pty.start(shell);

    Relay relay(terminal, pty, recorder, lineState, now);
    while (true) {
        // The shell is gone: nothing more to type
        if (!relay.output()) {
            ended = true;
            break;
        }
        const std::size_t count = terminal.read(keys, TICK);
        if (count == x::term::ITerminal::CLOSED) break;
        if (count == 0) relay.idle();
        else if (!relay.input({keys.data(), count})) break; // Ctrl+]
        const x::term::Size current = terminal.size();
        if (!(current == size)) {
            size = current;
            pty.resize(size);
        }
    }
    if (!ended) pty.terminate();
    terminal.write("\r\n" + utils::iomanip::reset() + "recording stopped\r\n");
}
