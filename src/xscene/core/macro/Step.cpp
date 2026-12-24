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

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/macro/Step.hpp"
#include <string_view>
#include <algorithm>
#include <charconv>
#include <cctype>
#include <string>
#include <vector>
#include <array>

static constexpr std::chrono::milliseconds LONGEST_WAIT{600000}; // ten minutes

struct KeyName {
    std::string_view name;
    std::string_view code;
};

static constexpr std::array<KeyName, 23> KEYS = {{
    {"ctrl", "ControlLeft"}, {"shift", "ShiftLeft"}, {"alt", "AltLeft"}, {"altgr", "AltRight"}, {"super", "MetaLeft"}, {"meta", "MetaLeft"},
    {"enter", "Enter"}, {"tab", "Tab"}, {"escape", "Escape"}, {"esc", "Escape"}, {"space", "Space"}, {"backspace", "Backspace"},
    {"delete", "Delete"}, {"insert", "Insert"}, {"up", "ArrowUp"}, {"down", "ArrowDown"}, {"left", "ArrowLeft"}, {"right", "ArrowRight"},
    {"home", "Home"}, {"end", "End"}, {"pageup", "PageUp"}, {"pagedown", "PageDown"}, {"menu", "ContextMenu"},
}};

[[noreturn]] static void reject(std::string_view step, const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "macro step '" + std::string(step) + "': " + why);
}

_nodiscard static std::chrono::milliseconds duration(std::string_view step, std::string_view value)
{
    long long count = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), count);
    const std::string_view unit(end, static_cast<std::size_t>(value.data() + value.size() - end));

    if (error != std::errc{} || count <= 0 || (unit != "ms" && unit != "s")) reject(step, "a wait is like 500ms or 2s");
    if (count > LONGEST_WAIT.count() / (unit == "s" ? 1000 : 1)) reject(step, "ten minutes at most");
    return std::chrono::milliseconds(unit == "s" ? count * 1000 : count);
}

// One character: a byte of ASCII or one UTF-8 sequence
_nodiscard static bool one_character(std::string_view name)
{
    if (name.empty()) return false;
    const unsigned char first = static_cast<unsigned char>(name.front());
    if (first < 0x80) return name.size() == 1 && std::isprint(first) != 0 && first != ' ';
    return name.size() == static_cast<std::size_t>(first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : 2);
}

_nodiscard std::string xscene::macro::key_code(std::string_view name)
{
    const auto known = std::ranges::find_if(KEYS, [name](const KeyName& key) {return key.name == name;});
    int function = 0;

    if (known != KEYS.end()) return std::string(known->code);
    if (name.size() < 2 || name.front() != 'f') return "";
    const auto [end, error] = std::from_chars(name.data() + 1, name.data() + name.size(), function);
    if (error != std::errc{} || end != name.data() + name.size() || function < 1 || function > 24) return "";
    return "F" + std::to_string(function);
}

_nodiscard std::string xscene::macro::key_name(std::string_view code)
{
    // The first name of a code is the one written
    const auto known = std::ranges::find_if(KEYS, [code](const KeyName& key) {return key.code == code;});
    int function = 0;

    if (known != KEYS.end()) return std::string(known->name);
    if (code.size() < 2 || code.front() != 'F') return "";
    const auto [end, error] = std::from_chars(code.data() + 1, code.data() + code.size(), function);
    if (error != std::errc{} || end != code.data() + code.size() || function < 1 || function > 24) return "";
    return "f" + std::to_string(function);
}

_nodiscard std::string xscene::macro::secret_hint(const std::string& name, const bool windows)
{
    if (windows) return "secret:" + name + " is not played on Windows: no keyring is read there";
    return "store its secret: secret-tool store --label=xscene xscene " + name;
}

_nodiscard xscene::macro::Step xscene::macro::parse_step(std::string_view step)
{
    xscene::macro::Step parsed;
    const std::size_t colon = step.find(':');
    const std::string_view word = colon == std::string_view::npos ? std::string_view{} : step.substr(0, colon);
    const std::string_view value = colon == std::string_view::npos ? std::string_view{} : step.substr(colon + 1);

    if (word == "text" || word == "window" || word == "run" || word == "secret" || word == "wait") {
        if (value.empty()) reject(step, "nothing after ':'");
        parsed.value = std::string(value);
        if (word == "text") parsed.kind = xscene::macro::StepKind::Text;
        else if (word == "window") parsed.kind = xscene::macro::StepKind::Window;
        else if (word == "run") parsed.kind = xscene::macro::StepKind::Run;
        else if (word == "secret") parsed.kind = xscene::macro::StepKind::Secret;
        else {
            parsed.kind = xscene::macro::StepKind::Wait;
            parsed.wait = duration(step, value);
        }
        // The name is an argument of a program of the system
        if (parsed.kind == xscene::macro::StepKind::Secret && (value.front() == '-' || !std::ranges::all_of(value, [](const unsigned char c) {return std::isalnum(c) != 0 || c == '-' || c == '_' || c == '.';})))
            reject(step, "the name of a secret is made of letters, digits, '-', '_' and '.'");
        return parsed;
    }

    for (std::size_t start = 0; start <= step.size();) {
        const std::size_t end = std::min(step.find('+', start), step.size());
        std::string name(step.substr(start, end - start));
        if (name.size() > 1) std::ranges::transform(name, name.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
        else if (name.size() == 1 && static_cast<unsigned char>(name.front()) < 0x80) name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
        if (name == "plus") name = "+";
        if (xscene::macro::key_code(name).empty() && !one_character(name)) reject(step, "unknown key (text to type starts with \"text:\")");
        parsed.keys.push_back(name);
        start = end + 1;
    }
    return parsed;
}
