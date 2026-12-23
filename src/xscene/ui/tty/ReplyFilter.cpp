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
##  @file ReplyFilter.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/tty/ReplyFilter.hpp"
#include <algorithm>
#include <cstddef>
#include <cctype>
#include <string>

static constexpr char ESC = '\x1b';
static constexpr std::string_view QUESTION = "\x1b[6n"; // xstyle: ignore LU-ANSI (searched, not written)
static constexpr std::size_t CONTROL_LIMIT = 64; // a longer unfinished "ESC [" is no report
static constexpr std::size_t HELD_LIMIT = 4096; // of a string reply kept while its end is waited
static constexpr std::size_t TYPED_LIMIT = 32; // longer than what is typed before a stop: a reply without its end

// "ESC ]", "ESC P" and "ESC _" are Alt keys too: the next byte tells a reply
_nodiscard static bool starts_reply(const char kind, const char next)
{
    const bool digit = std::isdigit(static_cast<unsigned char>(next)) != 0;

    if (kind == ']') return digit || next == 'l' || next == 'L'; // colour, clipboard, title
    if (kind == 'P') return digit || next == '>' || next == '!'; // settings, version, identifier
    return next == 'G'; // graphics
}

// A string reply ends with BEL or "ESC \"
_nodiscard static std::size_t string_reply(std::string_view bytes, std::string& typed)
{
    std::size_t i = 2;

    if (bytes.size() == 2) return 0;
    if (starts_reply(bytes[1], bytes[2])) {
        for (; i < bytes.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(bytes[i]);
            if (c == '\a') return i + 1;
            if (c == ESC) {
                if (i + 1 == bytes.size()) return 0;
                if (bytes[i + 1] == '\\') return i + 2;
                break;
            }
            if (c < 0x20 || c == 0x7F) break; // Enter, Ctrl+C: it was being typed
        }
        if (i == bytes.size()) return 0;
    }
    typed += bytes.substr(0, 2);
    return 2;
}

// "CSI row ; column R". "CSI 1 ; 2..8 R" is F3 with a modifier too: a report only when a position was asked
_nodiscard bool xscene::ui::tty::ReplyFilter::position_(std::string_view body)
{
    const std::size_t middle = body.find(';');

    if (middle == std::string_view::npos || body.find_first_not_of("0123456789;") != std::string_view::npos) return false;
    if (this->_questions > 0) {
        --this->_questions;
        return true;
    }
    const std::string_view column = body.substr(middle + 1);
    return body.substr(0, middle) != "1" || column.size() != 1 || column[0] < '2' || column[0] > '8';
}

_nodiscard std::size_t xscene::ui::tty::ReplyFilter::control_(std::string_view bytes, std::string& typed)
{
    std::size_t end = 2;

    while (end < bytes.size() && static_cast<unsigned char>(bytes[end]) >= 0x20 && static_cast<unsigned char>(bytes[end]) < 0x40)
        ++end;
    if (end == bytes.size()) {
        if (bytes.size() <= CONTROL_LIMIT) return 0;
        typed += bytes;
        return bytes.size();
    }
    // Broken by a control byte: left to the key parser, the byte read on its own
    if (static_cast<unsigned char>(bytes[end]) < 0x20) {
        typed += bytes.substr(0, end);
        return end;
    }
    if (bytes[end] != 'R' || !this->position_(bytes.substr(2, end - 2))) typed += bytes.substr(0, end + 1);
    return end + 1;
}

_nodiscard std::size_t xscene::ui::tty::ReplyFilter::sequence_(std::string_view bytes, std::string& typed)
{
    if (bytes.size() == 1) return 0;
    if (bytes[1] == '[') return this->control_(bytes, typed);
    if (bytes[1] == ']' || bytes[1] == 'P' || bytes[1] == '_') return string_reply(bytes, typed);
    // ESC twice: the first one is the Escape key
    const std::size_t used = bytes[1] == ESC ? 1 : 2;
    typed += bytes.substr(0, used);
    return used;
}

void xscene::ui::tty::ReplyFilter::shown(std::string_view output)
{
    const std::string text = this->_shown + std::string(output);

    for (std::size_t at = text.find(QUESTION); at != std::string::npos; at = text.find(QUESTION, at + 1))
        ++this->_questions;
    this->_shown = text.substr(text.size() - std::min(text.size(), QUESTION.size() - 1));
}

_nodiscard std::string xscene::ui::tty::ReplyFilter::feed(std::string_view input)
{
    std::string typed;
    std::size_t pos = 0;

    this->_held += input;
    const std::string_view held = this->_held;
    while (pos < held.size()) {
        if (held[pos] != ESC) {
            typed += held[pos++];
            continue;
        }
        const std::size_t used = this->sequence_(held.substr(pos), typed);
        if (used == 0) break; // the rest is not there yet
        pos += used;
    }
    this->_held.erase(0, pos);
    // As long as a clipboard: its start and its last byte tell where it ends
    if (this->_held.size() > HELD_LIMIT) this->_held.erase(3, this->_held.size() - 4);
    return typed;
}

_nodiscard std::string xscene::ui::tty::ReplyFilter::release(void)
{
    std::string typed;

    if (this->_held.size() <= TYPED_LIMIT) typed = this->_held;
    this->_held.clear();
    return typed;
}
