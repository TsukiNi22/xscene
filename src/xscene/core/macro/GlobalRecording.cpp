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
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/macro/GlobalRecording.hpp"
#include "xscene/core/macro/Step.hpp"
#include <string_view>
#include <algorithm>
#include <optional>
#include <cctype>
#include <string>
#include <vector>
#include <array>

static constexpr std::array<std::string_view, 8> MODIFIERS = {
    "ControlLeft", "ControlRight", "ShiftLeft", "ShiftRight", "AltLeft", "AltRight", "MetaLeft", "MetaRight",
};

// The names of the combination this key makes, the modifiers first; empty: nothing to record
_nodiscard static std::vector<std::string> names_of(const xscene::system::Captured& key)
{
    std::vector<std::string> names;
    std::string name = xscene::macro::key_name(key.code);
    const bool character = name.empty() || name == "space";

    if (std::ranges::find(MODIFIERS, key.code) != MODIFIERS.end()) return names;
    // A shortcut is written with the small letter, shift said apart
    if (name.empty()) {
        name = key.text;
        if (name.size() == 1) name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
        if (name == "+") name = "plus";
    }
    if (name.empty()) return names;
    if (key.ctrl) names.emplace_back("ctrl");
    if (key.alt) names.emplace_back("alt");
    if (key.meta) names.emplace_back("super");
    // Shift is already in a character typed alone
    if (key.shift && (!character || key.ctrl || key.alt || key.meta)) names.emplace_back("shift");
    names.push_back(name);
    return names;
}

xscene::macro::GlobalRecording::GlobalRecording(xscene::system::ICapture& capture, xscene::system::IDesktop& desktop, xscene::macro::Recorder& recorder,
    std::string_view stop, xscene::macro::Clock now)
: _capture{capture}, _desktop{desktop}, _recorder{recorder}, _now{std::move(now)}
{
    const xscene::macro::Step step = xscene::macro::parse_step(stop);

    if (step.kind != xscene::macro::StepKind::Keys)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "record.stop_key is not a combination of keys: " + std::string(stop));
    this->_stop = step.keys;
    std::ranges::sort(this->_stop);
    if (!this->_capture.available())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the keys of the desktop cannot be read: " + this->_capture.error());
}

_nodiscard std::string xscene::macro::GlobalRecording::focused_(void)
{
    for (const xscene::system::Window& window: this->_desktop.list())
        if (window.focused) return window.app;
    return "";
}

void xscene::macro::GlobalRecording::record_(const xscene::system::Captured& key, const std::vector<std::string>& names)
{
    const std::string app = this->focused_();

    if (app == "xscene") return;
    if (this->_started) this->_recorder.pause(std::chrono::duration_cast<std::chrono::milliseconds>(this->_now() - this->_last));
    this->_started = true;
    this->_last = this->_now();
    this->_recorder.window(app);
    if (!key.ctrl && !key.alt && !key.meta && !key.text.empty() && key.code != "Enter" && key.code != "Tab") {
        this->_recorder.text(key.text);
        return;
    }
    std::string combination;
    for (const std::string& name: names)
        combination += (combination.empty() ? "" : "+") + name;
    this->_recorder.key(combination);
}

_nodiscard bool xscene::macro::GlobalRecording::poll(const std::chrono::milliseconds timeout)
{
    std::optional<xscene::system::Captured> key = this->_capture.next(timeout);

    for (; key.has_value(); key = this->_capture.next(std::chrono::milliseconds{0})) {
        const std::vector<std::string> names = names_of(*key);
        if (names.empty()) continue;
        std::vector<std::string> sorted = names;
        std::ranges::sort(sorted);
        if (sorted == this->_stop) return false;
        this->record_(*key, names);
    }
    return this->_capture.error().empty();
}
