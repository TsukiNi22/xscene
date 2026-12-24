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

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/system/errors.hpp"
#include "xscene/core/macro/Player.hpp"
#include "xscene/core/app/matcher.hpp"
#include <optional>
#include <utility>
#include <cstdint>
#include <cstddef>
#include <chrono>
#include <string>
#include <vector>

static constexpr std::chrono::milliseconds STEP{100}; // between two looks at the windows
static constexpr std::chrono::milliseconds PACE{100}; // left to the application between two steps
static constexpr std::size_t CHUNK = 16; // bytes of text typed between two checks of the focus

// Bytes of the next part of a UTF-8 text: a character is never cut
_nodiscard static std::size_t chunk(const std::string& text, const std::size_t start)
{
    std::size_t end = start + CHUNK;

    if (end >= text.size()) return text.size() - start;
    while (end > start && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return end - start;
}

xscene::macro::Player::Player(xscene::macro::PlayerContext context, xscene::macro::PlayerOptions options)
: _context{std::move(context)}, _options{std::move(options)}
{
    /* Nothing */
}

_nodiscard std::optional<std::uint64_t> xscene::macro::Player::wait_(const std::string& name)
{
    for (std::chrono::milliseconds waited{0}; waited <= this->_options.timeout; waited += STEP) {
        const std::vector<xscene::system::Window> windows = this->_context.desktop.list();
        for (const xscene::system::Window& window: windows)
            if (xscene::app::same_app(window.app, {name})) return window.id;
        for (const xscene::system::Window& window: windows)
            if (window.title.find(name) != std::string::npos) return window.id;
        this->_context.sleep(STEP);
    }
    return std::nullopt;
}

_nodiscard bool xscene::macro::Player::focused_(const std::uint64_t window)
{
    for (const xscene::system::Window& open: this->_context.desktop.list())
        if (open.id == window) return open.focused;
    return false;
}

_nodiscard bool xscene::macro::Player::focus_(const std::uint64_t window)
{
    if (this->focused_(window)) return true;
    (void)this->_context.desktop.activate(window);
    for (std::chrono::milliseconds waited{0}; waited <= this->_options.timeout; waited += STEP) {
        this->_context.sleep(STEP);
        if (this->focused_(window)) return true;
    }
    return false;
}

_nodiscard std::string xscene::macro::Player::type_(const std::string& text, const std::uint64_t window)
{
    for (std::size_t start = 0; start < text.size(); start += chunk(text, start)) {
        if (start != 0 && !this->focused_(window)) return "the focus changed";
        if (!this->_context.keyboard.type(text.substr(start, chunk(text, start)))) return this->_context.keyboard.error();
    }
    return "";
}

_nodiscard std::string xscene::macro::Player::send_(const xscene::macro::Step& step, const std::uint64_t window)
{
    if (step.kind == xscene::macro::StepKind::Text) return this->type_(step.value, window);
    if (step.kind == xscene::macro::StepKind::Keys) return this->_context.keyboard.press(step.keys) ? "" : this->_context.keyboard.error();

    if (this->_options.windows) return "'secret:' steps are not played on Windows: no keyring is read there";

    // The value of a secret never goes in a message
    xscene::system::RunResult result = this->_context.launcher.run({{"secret-tool", "lookup", "xscene", step.value}, "", {}});
    while (!result.output.empty() && result.output.back() == '\n') result.output.pop_back();
    if (!result.ok() || result.output.empty())
        return "no secret '" + step.value + "' in the keyring (secret-tool store --label=xscene xscene " + step.value + ")";
    if (!this->focused_(window)) return "the focus changed"; // the keyring may have asked for its password
    return this->type_(result.output, window);
}

_nodiscard xscene::apply::ItemReport xscene::macro::Player::play(const xscene::scene::Macro& macro, const std::optional<std::uint64_t> window)
{
    const std::string& called = macro.name.empty() ? macro.after : macro.name;
    xscene::apply::ItemReport report{called.empty() ? "macro" : "macro " + called, xscene::apply::ItemStatus::Failed, ""};
    std::optional<std::uint64_t> target = window;
    std::vector<xscene::macro::Step> steps;
    bool holding = false; // something was sent to the target: the focus must stay on it
    std::size_t index = 0;

    try {
        for (const std::string& step: macro.keys)
            steps.push_back(xscene::macro::parse_step(step));
        for (const xscene::macro::Step& step: steps) {
            const std::string where = "stopped at step " + std::to_string(++index) + ": ";

            switch (step.kind) {
                case xscene::macro::StepKind::Wait: this->_context.sleep(step.wait); continue;
                case xscene::macro::StepKind::Run:
                    if (this->_options.windows) (void)this->_context.launcher.start({{"cmd.exe", "/C", step.value}, "", {}});
                    else (void)this->_context.launcher.start({{this->_options.shell, "-c", step.value}, "", {}});
                    continue;
                case xscene::macro::StepKind::Window:
                    target = this->wait_(step.value);
                    holding = false;
                    if (!target.has_value()) {report.detail = where + "no window '" + step.value + "'"; return report;}
                    continue;
                default: break;
            }

            if (!target.has_value()) {report.detail = where + "no window to type in, name one with window:"; return report;}
            if (!this->_context.keyboard.available()) {report.detail = where + this->_context.keyboard.error(); return report;}
            if (!holding && !this->focus_(*target)) {report.detail = where + "its window does not take the focus"; return report;}
            if (holding && !this->focused_(*target)) {report.detail = where + "the focus changed"; return report;}
            holding = true;
            const std::string failure = this->send_(step, *target);
            if (!failure.empty()) {report.detail = where + failure; return report;}
            this->_context.sleep(PACE);
        }
    } catch (const utils::exception::IException& e) {
        report.detail = xscene::system::error_text(e);
        return report;
    }
    report.status = xscene::apply::ItemStatus::Done;
    report.detail = std::to_string(steps.size()) + " steps";
    return report;
}
