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
##  @file Trust.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/Trust.hpp"
#include <x/app/service/Service.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <optional>
#include <string>

_nodiscard std::filesystem::path xscene::scene::Trust::file(const std::string& name) const
{
    x::app::check_name(name);
    return this->_folder / (name + ".toml");
}

_nodiscard bool xscene::scene::Trust::approved(const std::string& name, const std::string& content) const
{
    const std::optional<std::string> previous = this->previous(name);
    return previous.has_value() && *previous == content;
}

void xscene::scene::Trust::approve(const std::string& name, const std::string& content) const
{
    const std::filesystem::path file = this->file(name);
    x::app::make_private_folder(this->_folder);
    x::app::write_file(file, content);
}

void xscene::scene::Trust::forget(const std::string& name) const
{
    std::error_code error;

    std::filesystem::remove(this->file(name), error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "cannot forget the approval of '" + name + "': " + error.message());
}
