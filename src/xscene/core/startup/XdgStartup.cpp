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
##  @file XdgStartup.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/startup/XdgStartup.hpp"
#include "xscene/core/app/DesktopEntry.hpp"
#include "xscene/core/system/errors.hpp"
#include <x/app/paths/files.hpp>
#include <system_error>
#include <string_view>
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <set>

static constexpr std::size_t LIMIT = 64 * 1024; // of an entry

// The files "<something><extension>" of a folder, none when it cannot be read
static std::set<std::string> stems(const std::filesystem::path& folder, std::string_view extension)
{
    std::set<std::string> names;
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
        if (it->path().extension() == extension) names.insert(it->path().stem().string());
    return names;
}

// The content with "Hidden=true" as the only Hidden line of its group
static std::string hidden(std::string_view content)
{
    std::string text;
    bool inside = false;
    bool added = false;

    for (std::size_t start = 0; start < content.size();) {
        std::size_t end = content.find('\n', start);
        if (end == std::string_view::npos) end = content.size();
        const std::string_view line = content.substr(start, end - start);
        start = end + 1;

        if (line.starts_with('[')) inside = line.starts_with("[Desktop Entry]");
        if (inside && line.starts_with("Hidden")) continue;
        text += line;
        text += '\n';
        if (!added && line.starts_with("[Desktop Entry]")) {
            text += "Hidden=true\n";
            added = true;
        }
    }
    if (!added) text += "[Desktop Entry]\nHidden=true\n";
    return text;
}

_nodiscard xscene::startup::XdgFolders xscene::startup::xdg_folders(const x::app::Environment& environment, const std::filesystem::path& home, const std::filesystem::path& state)
{
    const std::filesystem::path config = environment("XDG_CONFIG_HOME").value_or("");
    const std::string dirs = environment("XDG_CONFIG_DIRS").value_or("");
    xscene::startup::XdgFolders folders{(config.is_absolute() ? config : home / ".config") / "autostart", {}, state / "startup"};

    for (std::size_t start = 0; start < dirs.size();) {
        const std::size_t end = std::min(dirs.find(':', start), dirs.size());
        const std::filesystem::path folder = dirs.substr(start, end - start);
        if (folder.is_absolute()) folders.system.push_back(folder / "autostart");
        start = end + 1;
    }
    if (folders.system.empty()) folders.system.emplace_back("/etc/xdg/autostart");
    return folders;
}

xscene::startup::XdgStartup::XdgStartup(xscene::startup::XdgFolders folders)
: _folders{std::move(folders)}
{
    /* Nothing */
}

_nodiscard std::optional<xscene::startup::Entry> xscene::startup::XdgStartup::entry_(const std::string& id) const
{
    std::vector<std::filesystem::path> files = {this->_folders.user};
    std::optional<xscene::startup::Entry> found;
    bool system = false;
    std::error_code ignored;

    files.insert(files.end(), this->_folders.system.begin(), this->_folders.system.end());
    for (std::size_t i = 0; i < files.size(); ++i) {
        const std::filesystem::path file = files[i] / (id + ".desktop");
        std::optional<std::string> content;
        // An unreadable entry is left out of the list, the other ones are still shown
        try {
            content = x::app::read_file(file, LIMIT);
        } catch (const utils::exception::IException&) {
            continue;
        }
        if (!content.has_value()) continue;
        const std::optional<xscene::app::DesktopEntry> parsed = xscene::app::parse_desktop_entry(id, *content);
        if (i != 0) system = true;
        if (!parsed.has_value()) continue;
        // The first file decides, the next ones only complete what it does not say
        if (!found.has_value()) found = xscene::startup::Entry{id, parsed->name, parsed->exec, !parsed->hidden && parsed->autostart, false, false};
        if (found->name.empty()) found->name = parsed->name;
        if (found->command.empty()) found->command = parsed->exec;
    }
    if (!found.has_value()) return std::nullopt;
    if (found->name.empty()) found->name = id;
    found->system = system;
    found->disabledHere = !found->enabled && std::filesystem::exists(this->journal_(id, ".written"), ignored);
    return found;
}

_nodiscard std::vector<xscene::startup::Entry> xscene::startup::XdgStartup::list(void) const
{
    std::set<std::string> ids = stems(this->_folders.user, ".desktop");
    std::vector<xscene::startup::Entry> entries;

    for (const std::filesystem::path& folder: this->_folders.system)
        ids.merge(stems(folder, ".desktop"));
    for (const std::string& id: ids) {
        const std::optional<xscene::startup::Entry> entry = this->entry_(id);
        if (entry.has_value()) entries.push_back(*entry);
    }
    return entries;
}

void xscene::startup::XdgStartup::forget_(const std::string& id) const
{
    std::error_code ignored;

    for (const char* kind: {".written", ".original", ".link"})
        (void)std::filesystem::remove(this->journal_(id, kind), ignored);
}

bool xscene::startup::XdgStartup::disable(const std::string& id)
{
    const std::vector<xscene::startup::Entry> entries = this->list();
    const auto entry = std::ranges::find_if(entries, [&id](const xscene::startup::Entry& known) {return known.id == id;});

    // An id of the list: never a path
    if (entry == entries.end()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no start-up entry '" + id + "'");
    if (!entry->enabled) return false;

    const std::filesystem::path file = this->_folders.user / (id + ".desktop");
    const bool link = std::filesystem::is_symlink(file);
    const std::optional<std::string> original = x::app::read_file(file, LIMIT);
    std::string content;

    if (original.has_value()) content = hidden(*original);
    else {
        std::string name = entry->name;
        std::ranges::replace(name, '\n', ' ');
        content = "[Desktop Entry]\nType=Application\nName=" + name + "\nHidden=true\n";
    }

    // The journal first: what is written can always be undone
    x::app::make_private_folder(this->_folders.journal);
    this->forget_(id);
    if (link) x::app::write_file(this->journal_(id, ".link"), std::filesystem::read_symlink(file).string());
    else if (original.has_value()) x::app::write_file(this->journal_(id, ".original"), *original);
    x::app::write_file(this->journal_(id, ".written"), content);
    // The link is replaced, the file it names is not ours to change
    if (link) (void)std::filesystem::remove(file);
    x::app::write_file(file, content, x::app::Access::Shared);
    return true;
}

void xscene::startup::XdgStartup::enable(const std::string& id)
{
    // Ids of the journal only, never a path
    if (!stems(this->_folders.journal, ".written").contains(id))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "'" + id + "' was not disabled by xscene");

    const std::filesystem::path file = this->_folders.user / (id + ".desktop");
    const std::optional<std::string> written = x::app::read_file(this->journal_(id, ".written"), LIMIT);
    const std::optional<std::string> current = x::app::read_file(file, LIMIT);
    const std::optional<std::string> original = x::app::read_file(this->journal_(id, ".original"), LIMIT);
    const std::optional<std::string> link = x::app::read_file(this->journal_(id, ".link"), LIMIT);

    // An override of ours which is gone: nothing left to undo
    if (!current.has_value() && !original.has_value() && !link.has_value()) return this->forget_(id);
    if (current != written) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "changed since it was disabled, left as it is: " + file.string());

    if (link.has_value()) {
        (void)std::filesystem::remove(file);
        std::filesystem::create_symlink(*link, file);
    } else if (original.has_value()) {
        x::app::write_file(file, *original, x::app::Access::Shared);
    } else {
        (void)std::filesystem::remove(file);
    }
    this->forget_(id);
}

_nodiscard std::vector<xscene::startup::Change> xscene::startup::XdgStartup::restore(void)
{
    std::vector<xscene::startup::Change> changes;

    for (const std::string& id: stems(this->_folders.journal, ".written")) {
        try {
            this->enable(id);
            changes.push_back({id, true, ""});
        } catch (const std::exception& e) {
            changes.push_back({id, false, xscene::system::error_text(e)});
        }
    }
    return changes;
}
