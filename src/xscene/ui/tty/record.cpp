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
        const xscene::macro::Clock& _now;
        x::term::KeyParser _parser;
        std::string _output; // the last bytes of the shell
        std::string _echo; // what it wrote since the typing of a line started
        std::chrono::steady_clock::time_point _last; // key typed
        std::size_t _reads = 0; // of the keyboard which gave characters to this line
        bool _retitle = true;
        bool _started = false; // a key was typed

        // ------------ Function ---------- //
        // A full screen application is shown: what it does not echo is not a password
        _nodiscard inline bool full_screen_(void) const
        {
            const std::size_t on = this->_output.rfind("\x1b[?1049h"); // xstyle: ignore LU-ANSI (searched, not written)
            const std::size_t off = this->_output.rfind("\x1b[?1049l"); // xstyle: ignore LU-ANSI (searched, not written)
            return on != std::string::npos && (off == std::string::npos || on > off);
        }

        void character_(const char32_t c)
        {
            std::string text;

            if (this->_reads == 0 && !this->_recorder.concealing() && xscene::ui::tty::asks_secret(this->_output)) this->_recorder.conceal();
            x::term::encode_utf8(c, text);
            this->_recorder.text(text);
        }

        void key_(const x::term::Key& key)
        {
            if (key.code == x::term::KeyCode::None) return;
            if (key.code == x::term::KeyCode::Char && !key.ctrl && !key.alt) return this->character_(key.ch);
            // A line typed over several reads of which nothing came back: the application hides it
            if (key.code == x::term::KeyCode::Enter && this->_reads >= 2 && !this->full_screen_() && xscene::ui::tty::visible_text(this->_echo).empty())
                this->_recorder.drop();
            this->_recorder.key(step_name(key));
        }
    public:
        // ------------ Function ---------- //
        // No key this tick, a lone ESC is the Escape key
        inline void idle(void) {if (this->_parser.pending()) this->events(this->_parser.flush());};

        // ---------- Pre-Function -------- //
        bool output(void); // false: the shell is gone
        void events(const std::vector<x::term::Event>& events);
        bool input(std::string_view bytes); // false: the stop key

        // ---------- Constructor --------- //
        Relay(x::term::ITerminal& terminal, x::term::IPty& pty, xscene::macro::Recorder& recorder, const xscene::macro::Clock& now)
        : _terminal{terminal}, _pty{pty}, _recorder{recorder}, _now{now}, _last{now()} { /* Nothing */ };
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
    this->_output += bytes;
    if (this->_output.size() > KEPT) this->_output.erase(0, this->_output.size() - KEPT);
    if (this->_reads != 0 && this->_echo.size() < KEPT) this->_echo += bytes;
    this->_retitle = true;
    return true;
}

void Relay::events(const std::vector<x::term::Event>& events)
{
    bool characters = false;
    bool line = false; // ended

    for (const x::term::Event& event: events) {
        const x::term::Key* key = std::get_if<x::term::Key>(&event);
        if (key == nullptr) continue;
        if (this->_started) this->_recorder.pause(std::chrono::duration_cast<std::chrono::milliseconds>(this->_now() - this->_last));
        this->_started = true;
        this->_last = this->_now();
        this->key_(*key);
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
        this->_pty.write(kept);
        this->events(this->_parser.feed(kept));
    }
    return stop == std::string_view::npos;
}

void xscene::ui::tty::record_terminal(x::term::ITerminal& terminal, x::term::IPty& pty, xscene::macro::Recorder& recorder, x::term::PtyOptions shell, const xscene::macro::Clock& now)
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

    Relay relay(terminal, pty, recorder, now);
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
