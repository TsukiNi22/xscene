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
##  @file SystemProcesses.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/platform/SystemProcesses.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/system.hpp>
#include <system_error>
#include <string_view>
#include <sys/stat.h>
#include <filesystem>
#include <unistd.h>
#include <optional>
#include <charconv>
#include <csignal>
#include <utility>
#include <string>
#include <vector>

// Fields of /proc/<pid>/stat after the name: state then parent. The name can hold spaces and ')'
static std::optional<std::pair<char, long long>> stat_fields(const std::filesystem::path& folder)
{
    const std::optional<std::string> content = x::app::read_file(folder / "stat", 4096);
    if (!content.has_value()) return std::nullopt;

    const std::size_t end = content->rfind(')');
    if (end == std::string::npos || end + 4 >= content->size()) return std::nullopt;
    long long parent = 0;
    (void)std::from_chars(content->data() + end + 4, content->data() + content->size(), parent);
    return std::make_pair((*content)[end + 2], parent);
}

// Arguments separated by null bytes
static std::vector<std::string> arguments_of(const std::filesystem::path& folder)
{
    const std::string content = x::app::read_file(folder / "cmdline", 64 * 1024).value_or("");
    std::vector<std::string> arguments;

    for (std::size_t start = 0; start < content.size();) {
        std::size_t end = content.find('\0', start);
        if (end == std::string::npos) end = content.size();
        arguments.push_back(content.substr(start, end - start));
        start = end + 1;
    }
    return arguments;
}

std::vector<xscene::system::Process> xscene::platform::SystemProcesses::list(void) const
{
    std::vector<xscene::system::Process> processes;
    const uid_t user = ::getuid();
    std::error_code error;

    for (std::filesystem::directory_iterator it("/proc", error); !error && it != std::filesystem::directory_iterator(); it.increment(error)) {
        const std::string number = it->path().filename().string();
        xscene::system::Process process;
        const auto [end, status] = std::from_chars(number.data(), number.data() + number.size(), process.pid);
        if (status != std::errc() || end != number.data() + number.size()) continue;

        struct stat info = {};
        if (::stat(it->path().c_str(), &info) != 0 || info.st_uid != user) continue;
        const std::optional<std::pair<char, long long>> fields = stat_fields(it->path());
        if (!fields.has_value() || fields->first == 'Z') continue;
        process.parent = fields->second;
        process.command = arguments_of(it->path());
        process.name = x::app::read_file(it->path() / "comm", 256).value_or("");
        if (process.name.ends_with('\n')) process.name.pop_back();

        std::error_code unreadable;
        const std::filesystem::path cwd = std::filesystem::read_symlink(it->path() / "cwd", unreadable);
        if (!unreadable) process.cwd = cwd.string();
        processes.push_back(std::move(process));
    }
    return processes;
}

bool xscene::platform::SystemProcesses::alive(const long long pid) const
{
    if (pid <= 0) return false;
    const std::optional<std::pair<char, long long>> fields = stat_fields(std::filesystem::path("/proc") / std::to_string(pid));
    return fields.has_value() && fields->first != 'Z';
}

std::string xscene::platform::SystemProcesses::boot(void) const
{
    std::string id = x::app::read_file("/proc/sys/kernel/random/boot_id", 256).value_or("");

    if (id.ends_with('\n')) id.pop_back();
    return id;
}

// A pid of 0 or below would reach a whole group of processes
bool xscene::platform::SystemProcesses::terminate(const long long pid) // xstyle: ignore CPP-SINGLE-STATEMENT - signals stay out of the header
{
    return pid > 1 && ::kill(static_cast<pid_t>(pid), SIGTERM) == 0;
}

bool xscene::platform::SystemProcesses::kill(const long long pid) // xstyle: ignore CPP-SINGLE-STATEMENT - signals stay out of the header
{
    return pid > 1 && ::kill(static_cast<pid_t>(pid), SIGKILL) == 0;
}
