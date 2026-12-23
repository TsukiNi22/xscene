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
##  @file Settings.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/settings/Settings.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/settings/Schema.hpp>
#include <x/app/paths/files.hpp>
#include <filesystem>
#include <string>

static const x::app::Schema<xscene::settings::Settings>& schema(void)
{
    static const x::app::Schema<xscene::settings::Settings> fields = [] {
        x::app::Schema<xscene::settings::Settings> built;
        built.field("terminal", &xscene::settings::Settings::terminal)
             .field("theme", &xscene::settings::Settings::theme, x::app::one_of<std::string>({"system", "dark", "light"}))
             .field("keep", &xscene::settings::Settings::keep)
             .field("protect", &xscene::settings::Settings::protect)
             .field("load.window_timeout", &xscene::settings::Settings::windowTimeout, x::app::clamp<int>(0, 300))
             .field("close.timeout", &xscene::settings::Settings::closeTimeout, x::app::clamp<int>(1, 300))
             .field("snapshot.auto", &xscene::settings::Settings::autoSnapshot)
             .field("snapshot.interval", &xscene::settings::Settings::snapshotInterval, x::app::clamp<int>(1, 1440))
             .field("login.close", &xscene::settings::Settings::loginClose)
             .field("login.delay", &xscene::settings::Settings::loginDelay, x::app::clamp<int>(5, 600))
             .field("record.stop_key", &xscene::settings::Settings::stopKey);
        return built;
    }();
    return fields;
}

xscene::settings::Settings xscene::settings::load_settings(const std::filesystem::path& file)
{
    x::app::Document document(file, x::app::Format::Toml);
    xscene::settings::Settings settings;

    if (document.load()) schema().read(document.values(), settings);
    return settings;
}

void xscene::settings::save_settings(const std::filesystem::path& file, const xscene::settings::Settings& settings)
{
    x::app::Document document(file, x::app::Format::Toml);

    x::app::make_private_folder(file.parent_path());
    (void)document.load();
    schema().write(settings, document.values());
    document.save();
}
