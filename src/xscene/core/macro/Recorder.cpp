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
#include <string_view>
#include <algorithm>
#include <cstddef>
#include <cctype>
#include <string>
#include <vector>
#include <chrono>

static constexpr std::chrono::milliseconds SHORTEST_WAIT{1000}; // a shorter pause is the pace of a person
static constexpr long long LONGEST_WAIT = 30; // seconds, the rest is thinking

// The name of a secret is an argument of a program: only what parse_step takes
_nodiscard static std::string secret_prefix(std::string_view owner)
{
    std::string prefix(owner);

    std::ranges::replace_if(prefix, [](const unsigned char c) {return c >= 0x80 || (std::isalnum(c) == 0 && c != '-' && c != '_' && c != '.');}, '_');
    prefix.erase(0, prefix.find_first_not_of('-'));
    return prefix.empty() ? "macro" : prefix;
}

xscene::macro::Recorder::Recorder(std::string_view owner)
: _prefix{secret_prefix(owner)}
{
    /* Nothing */
}

void xscene::macro::Recorder::flush_(void)
{
    if (this->_text.empty()) return;
    this->_steps.push_back("text:" + this->_text);
    this->_text.clear();
}

void xscene::macro::Recorder::end_secret_(void)
{
    if (this->_typed) this->_steps.push_back("secret:" + this->_prefix + ".password" + std::to_string(++this->_secrets));
    this->_concealed = false;
    this->_typed = false;
}

void xscene::macro::Recorder::text(std::string_view typed)
{
    if (typed.empty()) return;
    if (this->_concealed) this->_typed = true;
    else this->_text += typed;
}

void xscene::macro::Recorder::key(const std::string& combination)
{
    if (this->_concealed) {
        if (combination == "enter" || combination == "tab") {
            this->end_secret_();
            this->_steps.push_back(combination);
        } else if (combination == "ctrl+c" || combination == "ctrl+d" || combination == "escape") {
            // Given up: there is no secret to read
            this->_concealed = false;
            this->_typed = false;
            this->_steps.push_back(combination);
        }
        return; // the other keys edit the secret
    }

    // A mistake corrected while typing is not replayed
    if (combination == "backspace" && !this->_text.empty()) {
        while (!this->_text.empty() && (static_cast<unsigned char>(this->_text.back()) & 0xC0) == 0x80) this->_text.pop_back();
        if (!this->_text.empty()) this->_text.pop_back();
        return;
    }
    this->flush_();
    this->_steps.push_back(combination);
}

void xscene::macro::Recorder::pause(const std::chrono::milliseconds time)
{
    // Inside a text a pause means nothing, after a key something may be loading
    if (time < SHORTEST_WAIT || !this->_text.empty() || this->_concealed || this->_steps.empty()) return;
    if (this->_steps.back().starts_with("wait:")) return;
    this->_steps.push_back("wait:" + std::to_string(std::min<long long>((time.count() + 999) / 1000, LONGEST_WAIT)) + "s");
}

void xscene::macro::Recorder::window(const std::string& app)
{
    if (app.empty() || app == this->_window) return;
    // A secret asked for stays hidden in the next window: what was typed of it in this one is a secret of its own
    const bool hidden = this->_concealed;
    if (this->_typed) this->end_secret_();
    this->flush_();
    this->_window = app;
    this->_steps.push_back("window:" + app);
    this->_concealed = hidden;
}

void xscene::macro::Recorder::conceal(void)
{
    if (this->_concealed) return;
    this->flush_();
    this->_concealed = true;
}

void xscene::macro::Recorder::drop(void)
{
    if (this->_concealed) return;
    this->_typed = !this->_text.empty();
    this->_text.clear();
    this->_concealed = true;
}

_nodiscard std::vector<std::string> xscene::macro::Recorder::finish(void)
{
    std::vector<std::string> steps;

    if (this->_concealed) this->end_secret_();
    this->flush_();
    // Nothing comes after them
    while (!this->_steps.empty() && (this->_steps.back().starts_with("wait:") || this->_steps.back().starts_with("window:")))
        this->_steps.pop_back();
    steps.swap(this->_steps);
    this->_window.clear();
    this->_secrets = 0;
    return steps;
}
