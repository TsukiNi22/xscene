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
##  @file DesktopEntry.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/app/DesktopEntry.hpp"
#include <string_view>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>

// Escapes of a value of a desktop file, applied before the ones of the Exec line
static std::string unescape(std::string_view value)
{
    std::string text;

    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\' || i + 1 == value.size()) {text += value[i]; continue;}
        const char next = value[++i];
        if (next == 's') text += ' ';
        else if (next == 'n') text += '\n';
        else if (next == 't') text += '\t';
        else if (next == 'r') text += '\r';
        else if (next == '\\') text += '\\';
        else text += std::string{'\\', next};
    }
    return text;
}

std::optional<xscene::app::DesktopEntry> xscene::app::parse_desktop_entry(std::string_view id, std::string_view content)
{
    xscene::app::DesktopEntry entry;
    std::string type;
    bool inside = false;

    entry.id = id;
    for (std::size_t start = 0; start < content.size();) {
        std::size_t end = content.find('\n', start);
        if (end == std::string_view::npos) end = content.size();
        std::string_view line = content.substr(start, end - start);
        start = end + 1;

        if (line.ends_with('\r')) line.remove_suffix(1);
        if (line.starts_with('[')) {inside = line == "[Desktop Entry]"; continue;}
        const std::size_t equal = line.find('=');
        if (!inside || line.starts_with('#') || equal == std::string_view::npos) continue;

        std::string_view key = line.substr(0, equal);
        std::string_view value = line.substr(equal + 1);
        while (key.ends_with(' '))
            key.remove_suffix(1);
        while (value.starts_with(' '))
            value.remove_prefix(1);

        if (key == "Type") type = value;
        else if (key == "Name") entry.name = unescape(value);
        else if (key == "Exec") entry.exec = unescape(value);
        else if (key == "StartupWMClass") entry.wmClass = unescape(value);
        else if (key == "Path") entry.folder = unescape(value);
        else if (key == "Hidden") entry.hidden = value == "true";
        else if (key == "NoDisplay") entry.noDisplay = value == "true";
        else if (key == "Terminal") entry.terminal = value == "true";
        else if (key == "X-GNOME-Autostart-enabled") entry.autostart = value != "false";
    }
    if (type != "Application" && !(type.empty() && entry.hidden)) return std::nullopt;
    return entry;
}

std::vector<std::string> xscene::app::split_exec(std::string_view exec)
{
    std::vector<std::string> arguments;
    std::string argument;
    bool quoted = false;
    bool started = false;

    for (std::size_t i = 0; i < exec.size(); ++i) {
        const char c = exec[i];
        if (quoted) {
            if (c == '"') quoted = false;
            else if (c == '\\' && i + 1 < exec.size() && std::string_view("\"`$\\").find(exec[i + 1]) != std::string_view::npos) argument += exec[++i];
            else argument += c;
        } else if (c == '"') {
            quoted = true;
            started = true;
        } else if (c == ' ') {
            if (started) arguments.push_back(argument);
            argument.clear();
            started = false;
        } else {
            argument += c;
            started = true;
        }
    }
    if (started) arguments.push_back(argument);
    return arguments;
}

// One command of the Exec line with these items
static std::vector<std::string> expand(const xscene::app::DesktopEntry& entry, const std::vector<std::string>& arguments, const std::vector<std::string>& items)
{
    std::vector<std::string> command;
    bool taken = false;

    for (const std::string& argument: arguments) {
        if (argument == "%f" || argument == "%u" || argument == "%F" || argument == "%U") {
            command.insert(command.end(), items.begin(), items.end());
            taken = true;
            continue;
        }
        if (argument == "%i") continue; // the icon is of no use here

        std::string expanded;
        bool code = false;
        for (std::size_t i = 0; i < argument.size(); ++i) {
            if (argument[i] != '%' || i + 1 == argument.size()) {expanded += argument[i]; continue;}
            const char next = argument[++i];
            code = true;
            if (next == '%') expanded += '%';
            else if (next == 'c') expanded += entry.name;
            else if (next == 'k') expanded += entry.file;
            else if ((next == 'f' || next == 'u') && !items.empty()) {expanded += items.front(); taken = true;}
        }
        if (!expanded.empty() || !code) command.push_back(expanded);
    }
    if (!taken) command.insert(command.end(), items.begin(), items.end());
    return command;
}

std::vector<std::vector<std::string>> xscene::app::exec_commands(const xscene::app::DesktopEntry& entry, const std::vector<std::string>& items)
{
    const std::vector<std::string> arguments = xscene::app::split_exec(entry.exec);
    std::vector<std::vector<std::string>> commands;
    bool single = false;
    bool list = false;

    if (arguments.empty()) return commands;
    for (const std::string& argument: arguments) {
        if (argument.find("%f") != std::string::npos || argument.find("%u") != std::string::npos) single = true;
        if (argument == "%F" || argument == "%U") list = true;
    }

    if (!single || list || items.size() < 2) return {expand(entry, arguments, items)};
    for (const std::string& item: items)
        commands.push_back(expand(entry, arguments, {item}));
    return commands;
}
