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
##  @file WindowsStartup.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/startup/WindowsStartup.hpp"
#include "xscene/core/system/errors.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <set>

static constexpr std::size_t LIMIT = 256 * 1024; // of the journal
static const std::string VERSION_KEY = "Software\\Microsoft\\Windows\\CurrentVersion\\";
static const std::string APPROVED_KEY = VERSION_KEY + "Explorer\\StartupApproved\\";
// What the Task Manager writes to disable: an odd first byte
static const std::string DISABLED_STATE = "030000000000000000000000";

// The last hexadecimal digit of the first byte tells the state
static bool enabled_state(const std::map<std::string, std::string>& states, const std::string& name)
{
    const auto it = states.find(name);

    if (it == states.end() || it->second.size() < 2) return true;
    return std::string_view("02468ACEace").find(it->second[1]) != std::string_view::npos;
}

// reg.exe prints in the code page of the console: such a name may not come back as it is
static bool portable(const std::string& name)
{
    return std::ranges::all_of(name, [](const char c) {return static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) < 127;});
}

_nodiscard xscene::startup::WindowsFolders xscene::startup::windows_folders(const x::app::Environment& environment, const std::filesystem::path& state)
{
    static const std::filesystem::path MENU = std::filesystem::path("Microsoft") / "Windows" / "Start Menu" / "Programs" / "Startup";
    const std::filesystem::path user = environment("APPDATA").value_or("");
    const std::filesystem::path common = environment("ProgramData").value_or("");

    return {user.empty() ? user : user / MENU, common.empty() ? common : common / MENU, state / "startup" / "windows"};
}

xscene::startup::WindowsStartup::WindowsStartup(xscene::system::ILauncher& launcher, xscene::startup::WindowsFolders folders)
: _launcher{launcher}, _folders{std::move(folders)}
{
    /* Nothing */
}

_nodiscard std::map<std::string, std::string> xscene::startup::WindowsStartup::values_(const std::string& key) const
{
    const xscene::system::RunResult result = this->_launcher.run({{"reg", "query", key}, "", {}});
    std::map<std::string, std::string> values;

    // A key which does not exist is an empty one, a reg.exe which cannot run is an error
    if (result.code < 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "reg.exe cannot be run");
    if (!result.ok()) return values;

    // "    name    REG_SZ    data"
    for (std::size_t start = 0; start < result.output.size();) {
        const std::size_t end = std::min(result.output.find('\n', start), result.output.size());
        std::string_view line = std::string_view(result.output).substr(start, end - start);
        start = end + 1;

        if (line.ends_with('\r')) line.remove_suffix(1);
        if (!line.starts_with("    ")) continue;
        line.remove_prefix(4);
        const std::size_t type = line.find("    REG_");
        if (type == std::string_view::npos) continue;
        const std::size_t data = line.find("    ", type + 4);
        values.emplace(std::string(line.substr(0, type)), data == std::string_view::npos ? "" : std::string(line.substr(data + 4)));
    }
    return values;
}

_nodiscard std::vector<xscene::startup::WindowsEntry> xscene::startup::WindowsStartup::entries_(void) const
{
    const std::vector<xscene::startup::Disabled> journal = this->journal_();
    std::vector<xscene::startup::WindowsEntry> entries;
    std::set<std::string> ids;

    const auto add = [&](std::string id, const std::string& name, const std::string& command, const std::string& approved, const bool system, const bool enabled) { // xstyle: ignore CPP-AUTO (a lambda)
        // The same name for every user too: told apart
        if (!ids.insert(id).second) id += "@all";
        const bool ours = !enabled && std::ranges::any_of(journal, [&id](const xscene::startup::Disabled& line) {return line.id == id;});
        entries.push_back({{id, name, command, enabled, system, ours}, approved});
    };

    // The keys: the user first, then every user (64 and 32 bits)
    const std::map<std::string, std::string> userStates = this->values_("HKCU\\" + APPROVED_KEY + "Run");

    for (const auto &[name, command]: this->values_("HKCU\\" + VERSION_KEY + "Run"))
        add(name, name, command, "Run", false, enabled_state(userStates, name));

    for (const auto &[hive, approved]: {std::pair<std::string, std::string>{"HKLM\\" + VERSION_KEY, "Run"},
                                        std::pair<std::string, std::string>{"HKLM\\Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\", "Run32"}}) {
        const std::map<std::string, std::string> states = this->values_("HKLM\\" + APPROVED_KEY + approved);

        for (const auto &[name, command]: this->values_(hive + "Run"))
            add(name, name, command, approved, true, enabled_state(states, name));
    }

    // The folders
    for (const auto &[folder, system]: {std::pair<std::filesystem::path, bool>{this->_folders.user, false}, std::pair<std::filesystem::path, bool>{this->_folders.common, true}}) {
        const std::map<std::string, std::string> states = this->values_(std::string(system ? "HKLM\\" : "HKCU\\") + APPROVED_KEY + "StartupFolder");
        std::set<std::filesystem::path> files;
        std::error_code error;

        if (folder.empty()) continue;
        for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
            if (it->path().filename() != "desktop.ini") files.insert(it->path());
        for (const std::filesystem::path& file: files) {
            const std::string name = file.filename().string();
            add(name, file.stem().string(), file.string(), "StartupFolder", system, enabled_state(states, name));
        }
    }
    return entries;
}

_nodiscard std::vector<xscene::startup::Entry> xscene::startup::WindowsStartup::list(void) const
{
    std::vector<xscene::startup::Entry> entries;

    for (const xscene::startup::WindowsEntry& known: this->entries_())
        entries.push_back(known.entry);
    return entries;
}

_nodiscard std::vector<xscene::startup::Disabled> xscene::startup::WindowsStartup::journal_(void) const
{
    const std::string content = x::app::read_file(this->_folders.journal, LIMIT).value_or("");
    std::vector<xscene::startup::Disabled> lines;

    // "approved <tab> previous <tab> id"
    for (std::size_t start = 0; start < content.size();) {
        const std::size_t end = std::min(content.find('\n', start), content.size());
        const std::string line = content.substr(start, end - start);
        start = end + 1;

        const std::size_t first = line.find('\t');
        const std::size_t second = first == std::string::npos ? first : line.find('\t', first + 1);
        if (second == std::string::npos) continue;
        lines.push_back({line.substr(0, first), line.substr(first + 1, second - first - 1), line.substr(second + 1)});
    }
    return lines;
}

void xscene::startup::WindowsStartup::keep_(const std::vector<xscene::startup::Disabled>& lines) const
{
    std::string content;

    for (const xscene::startup::Disabled& line: lines)
        content += line.approved + '\t' + line.previous + '\t' + line.id + '\n';
    x::app::make_private_folder(this->_folders.journal.parent_path());
    x::app::write_file(this->_folders.journal, content);
}

void xscene::startup::WindowsStartup::forget_(const std::string& id) const
{
    std::vector<xscene::startup::Disabled> lines = this->journal_();

    std::erase_if(lines, [&id](const xscene::startup::Disabled& line) {return line.id == id;});
    this->keep_(lines);
}

void xscene::startup::WindowsStartup::set_(const std::string& approved, const std::string& id, const std::string& data) const
{
    const std::string key = "HKCU\\" + APPROVED_KEY + approved;
    xscene::system::Launch launch{{"reg", "add", key, "/v", id, "/t", "REG_BINARY", "/d", data, "/f"}, "", {}};

    if (data == "-") launch.argv = {"reg", "delete", key, "/v", id, "/f"};
    const xscene::system::RunResult result = this->_launcher.run(launch);
    if (!result.ok()) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "reg.exe refused to change '" + id + "': " + result.output);
}

bool xscene::startup::WindowsStartup::disable(const std::string& id)
{
    const std::vector<xscene::startup::WindowsEntry> entries = this->entries_();
    const auto known = std::ranges::find_if(entries, [&id](const xscene::startup::WindowsEntry& entry) {return entry.entry.id == id;});

    if (known == entries.end()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no start-up entry '" + id + "'");
    if (!known->entry.enabled) return false;
    if (known->entry.system) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "'" + id + "' is installed for every user: only an administrator can disable it (Task Manager, Startup apps)");
    if (!portable(id)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "'" + id + "' has characters reg.exe may not give back: disable it in the Task Manager");

    const std::map<std::string, std::string> states = this->values_("HKCU\\" + APPROVED_KEY + known->approved);
    const auto state = states.find(id);
    std::vector<xscene::startup::Disabled> lines = this->journal_();

    // The journal first: what is written can always be undone
    std::erase_if(lines, [&id](const xscene::startup::Disabled& line) {return line.id == id;});
    lines.push_back({known->approved, state == states.end() || state->second.empty() ? "-" : state->second, id});
    this->keep_(lines);
    try {
        this->set_(known->approved, id, DISABLED_STATE);
    } catch (const utils::exception::IException&) {
        this->forget_(id);
        throw;
    }
    return true;
}

void xscene::startup::WindowsStartup::enable(const std::string& id)
{
    const std::vector<xscene::startup::Disabled> lines = this->journal_();
    const auto line = std::ranges::find_if(lines, [&id](const xscene::startup::Disabled& disabled) {return disabled.id == id;});

    if (line == lines.end()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "'" + id + "' was not disabled by xscene");

    const std::map<std::string, std::string> states = this->values_("HKCU\\" + APPROVED_KEY + line->approved);
    const auto state = states.find(id);
    const std::string current = state == states.end() ? "-" : state->second;

    // Our value is gone and there was none before: nothing left to undo
    if (current == "-" && line->previous == "-") return this->forget_(id);
    if (current != DISABLED_STATE) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "'" + id + "' changed since it was disabled, left as it is");
    this->set_(line->approved, id, line->previous);
    this->forget_(id);
}

_nodiscard std::vector<xscene::startup::Change> xscene::startup::WindowsStartup::restore(void)
{
    std::vector<xscene::startup::Change> changes;

    for (const xscene::startup::Disabled& line: this->journal_()) {
        try {
            this->enable(line.id);
            changes.push_back({line.id, true, ""});
        } catch (const std::exception& e) {
            changes.push_back({line.id, false, xscene::system::error_text(e)});
        }
    }
    return changes;
}
