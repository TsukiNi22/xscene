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
##  @file KeyboardAdapter.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/platform/KeyboardAdapter.hpp"
#include "xscene/platform/keep_loaded.hpp"
#include "xscene/core/macro/Step.hpp"
#include <x/desktop/input/keymap.hpp>
#include <string_view>
#include <optional>
#include <cctype>
#include <ranges>
#include <string>
#include <vector>

_nodiscard std::string xscene::platform::KeyboardAdapter::code_(const std::string& name) const
{
    const std::string known = xscene::macro::key_code(name);

    if (!known.empty()) return known;
    // The layout of the session first: a letter is not at the same place on every keyboard
    const std::string placed = this->_injector->codeOf(name);
    if (!placed.empty() || name.size() != 1) return placed;
    const std::optional<x::desktop::TextKey> key = x::desktop::text_key(static_cast<char32_t>(static_cast<unsigned char>(name.front())));
    return key.has_value() ? std::string(key->code) : "";
}

_nodiscard bool xscene::platform::KeyboardAdapter::available(void)
{
    if (!this->_tried) {
        x::desktop::InjectorOptions options;
        options.name = "xscene";
        xscene::platform::keep_loaded("libXtst.so.6"); // XTest
        this->_injector = x::desktop::create_injector(options, this->_error);
        this->_tried = true;
    }
    return this->_injector != nullptr;
}

bool xscene::platform::KeyboardAdapter::press(const std::vector<std::string>& keys)
{
    std::vector<std::string> codes;

    if (!this->available()) return false;
    for (const std::string& name: keys) {
        const std::string code = this->code_(name);
        if (code.empty()) {
            this->_error = "no key for '" + name + "' on this layout";
            return false;
        }
        codes.push_back(code);
    }
    for (const std::string& code: codes)
        this->_injector->key(code, true);
    for (const std::string& code: codes | std::views::reverse)
        this->_injector->key(code, false);
    this->_error = this->_injector->error();
    if (this->_error.empty()) return true;
    this->_injector->releaseAll(); // no key left held
    return false;
}

bool xscene::platform::KeyboardAdapter::type(std::string_view text)
{
    if (!this->available()) return false;
    this->_injector->text(text);
    this->_error = this->_injector->error();
    return this->_error.empty();
}
