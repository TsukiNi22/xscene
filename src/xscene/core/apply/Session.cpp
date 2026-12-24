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
##  @file Session.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/Session.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <string>

static constexpr const char* CURRENT = "auto";
static constexpr const char* PREVIOUS = "previous";
static constexpr const char* DISMISSED = "dismissed";

// A snapshot of another start is set aside; without a boot id nothing is moved
void xscene::apply::Session::rotate_(const std::string& boot) const
{
    const std::string saved = x::app::read_file(this->_folder / "boot", 256).value_or("");

    if (boot.empty() || saved == boot || !this->_store.contains(CURRENT)) return;
    x::app::move_file(this->_store.file(CURRENT), this->_store.file(PREVIOUS));
    (void)std::filesystem::remove(this->_folder / DISMISSED); // another one to offer
}

bool xscene::apply::Session::save(const xscene::scene::Scene& scene, const std::string& boot) const
{
    this->rotate_(boot);
    if (scene.terminals.empty() && scene.apps.empty()) return false;
    this->_store.save(CURRENT, scene);
    x::app::write_file(this->_folder / "boot", boot);
    return true;
}

_nodiscard std::optional<xscene::scene::Scene> xscene::apply::Session::previous(const std::string& boot) const
{
    this->rotate_(boot);
    if (!this->_store.contains(PREVIOUS)) return std::nullopt;
    return this->_store.load(PREVIOUS);
}

void xscene::apply::Session::dismiss(void) const // xstyle: ignore CPP-SINGLE-STATEMENT - uses the file names of this .cpp
{
    if (this->_store.contains(PREVIOUS)) x::app::write_file(this->_folder / DISMISSED, "");
}

_nodiscard bool xscene::apply::Session::dismissed(void) const
{
    std::error_code error;
    return std::filesystem::is_regular_file(this->_folder / DISMISSED, error);
}

void xscene::apply::Session::forget(void) const // xstyle: ignore CPP-SINGLE-STATEMENT - uses the file names of this .cpp
{
    (void)this->_store.remove(PREVIOUS);
}
