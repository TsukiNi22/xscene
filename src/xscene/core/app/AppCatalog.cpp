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
##  @file AppCatalog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/app/AppCatalog.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/text.hpp>
#include <system_error>
#include <string_view>
#include <filesystem>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <map>

std::vector<std::filesystem::path> xscene::app::application_folders(const x::app::Environment& environment, const std::filesystem::path& home)
{
    const std::string data = environment("XDG_DATA_HOME").value_or((home / ".local" / "share").string());
    const std::string dirs = environment("XDG_DATA_DIRS").value_or("/usr/local/share:/usr/share");
    std::vector<std::filesystem::path> folders = {std::filesystem::path(data) / "applications"};

    for (std::size_t start = 0; start < dirs.size();) {
        std::size_t end = dirs.find(':', start);
        if (end == std::string::npos) end = dirs.size();
        if (end > start) folders.push_back(std::filesystem::path(dirs.substr(start, end - start)) / "applications");
        start = end + 1;
    }
    return folders;
}

xscene::app::AppCatalog::AppCatalog(std::vector<std::filesystem::path> folders)
: _folders{std::move(folders)}
{
    /* Nothing */
}

std::optional<xscene::app::DesktopEntry> xscene::app::AppCatalog::read_(const std::filesystem::path& file) const
{
    const std::optional<std::string> content = x::app::read_file(file, 1024 * 1024);
    if (!content.has_value()) return std::nullopt;

    std::optional<xscene::app::DesktopEntry> entry = xscene::app::parse_desktop_entry(file.stem().string(), *content);
    if (entry.has_value()) entry->file = file.string();
    return entry;
}

std::optional<xscene::app::DesktopEntry> xscene::app::AppCatalog::find(std::string_view id) const
{
    if (id.ends_with(".desktop")) id.remove_suffix(8);
    // A path is a program, not an id
    if (id.empty() || id.find_first_of("/\\") != std::string_view::npos) return std::nullopt;

    for (const std::filesystem::path& folder: this->_folders) {
        std::optional<xscene::app::DesktopEntry> entry = this->read_(folder / (std::string(id) + ".desktop"));
        if (entry.has_value()) return entry->hidden ? std::nullopt : entry;
    }
    const std::string wanted = x::app::lower(id);
    for (const xscene::app::DesktopEntry& entry: this->all())
        if (x::app::lower(entry.id) == wanted) return entry;
    return std::nullopt;
}

std::optional<xscene::app::DesktopEntry> xscene::app::AppCatalog::findWindow(std::string_view app) const
{
    const std::string wanted = x::app::lower(app);
    std::optional<xscene::app::DesktopEntry> tail;

    if (wanted.empty()) return std::nullopt;
    for (const xscene::app::DesktopEntry& entry: this->all()) {
        const std::string id = x::app::lower(entry.id);
        if (id == wanted || x::app::lower(entry.wmClass) == wanted) return entry;
        // "org.gnome.Nautilus" for a window "nautilus"
        if (!tail.has_value() && id.ends_with("." + wanted)) tail = entry;
    }
    return tail;
}

std::vector<xscene::app::DesktopEntry> xscene::app::AppCatalog::all(void) const
{
    std::map<std::string, xscene::app::DesktopEntry> entries;

    for (const std::filesystem::path& folder: this->_folders) {
        std::error_code error;
        for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
            if (it->path().extension() != ".desktop") continue;
            const std::string id = it->path().stem().string();
            if (entries.contains(id)) continue;
            std::optional<xscene::app::DesktopEntry> entry = this->read_(it->path());
            if (entry.has_value()) entries.emplace(id, std::move(*entry));
        }
    }

    std::vector<xscene::app::DesktopEntry> list;
    for (auto &[_, entry]: entries)
        if (!entry.hidden) list.push_back(std::move(entry));
    return list;
}
