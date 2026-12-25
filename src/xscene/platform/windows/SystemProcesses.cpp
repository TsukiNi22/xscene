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
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <utils/utils.hpp>
#include "xscene/platform/SystemProcesses.hpp"
#include <windows.h> // before what needs it
#include <x/app/system.hpp>
#include <filesystem>

#include <tlhelp32.h> // needs windows.h first
#include <utility>
#include <string>
#include <vector>

// Full path of the program, "" when it belongs to someone else
static std::string program_of(const DWORD pid)
{
    const HANDLE process = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process == nullptr) return "";

    wchar_t path[32768];
    DWORD size = 32768;
    const BOOL read = ::QueryFullProcessImageNameW(process, 0, path, &size);
    (void)::CloseHandle(process);
    if (read == FALSE) return "";
    const std::u8string utf8 = std::filesystem::path(std::wstring(path, size)).u8string();
    return std::string(utf8.begin(), utf8.end());
}

// The command line and the folder of another process are not readable without debug rights
std::vector<xscene::system::Process> xscene::platform::SystemProcesses::list(void) const
{
    std::vector<xscene::system::Process> processes;
    const HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snapshot == INVALID_HANDLE_VALUE) return processes;
    PROCESSENTRY32W entry = {};
    entry.dwSize = sizeof(entry);
    for (BOOL more = ::Process32FirstW(snapshot, &entry); more != FALSE; more = ::Process32NextW(snapshot, &entry)) {
        const std::string program = program_of(entry.th32ProcessID);
        if (program.empty()) continue;
        xscene::system::Process process;
        process.pid = static_cast<long long>(entry.th32ProcessID);
        process.parent = static_cast<long long>(entry.th32ParentProcessID);
        process.name = std::filesystem::path(program).stem().string();
        process.command = {program};
        processes.push_back(std::move(process));
    }
    (void)::CloseHandle(snapshot);
    return processes;
}

bool xscene::platform::SystemProcesses::alive(const long long pid) const
{
    if (pid <= 0) return false;
    const HANDLE process = ::OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
    if (process == nullptr) return false;
    const bool running = ::WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
    (void)::CloseHandle(process);
    return running;
}

// Counter of the starts of Windows
std::string xscene::platform::SystemProcesses::boot(void) const
{
    DWORD number = 0;
    DWORD size = sizeof(number);
    const LSTATUS status = ::RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters", L"BootId", RRF_RT_REG_DWORD, nullptr, &number, &size);

    return status == ERROR_SUCCESS ? std::to_string(number) : "";
}

// Target of the close requests of one process
struct CloseRequest {
    DWORD pid = 0;
    bool sent = false;
};

static BOOL CALLBACK close_window(HWND window, LPARAM data)
{
    CloseRequest* request = reinterpret_cast<CloseRequest*>(data);
    DWORD pid = 0;

    (void)::GetWindowThreadProcessId(window, &pid);
    if (pid == request->pid && ::IsWindowVisible(window) != FALSE && ::PostMessageW(window, WM_CLOSE, 0, 0) != FALSE)
        request->sent = true;
    return TRUE;
}

bool xscene::platform::SystemProcesses::terminate(const long long pid)
{
    CloseRequest request{static_cast<DWORD>(pid), false};

    if (pid > 0) (void)::EnumWindows(close_window, reinterpret_cast<LPARAM>(&request));
    return request.sent;
}

bool xscene::platform::SystemProcesses::kill(const long long pid)
{
    if (pid <= 0) return false;
    const HANDLE process = ::OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
    if (process == nullptr) return false;
    const bool killed = ::TerminateProcess(process, 1) != FALSE;
    (void)::CloseHandle(process);
    return killed;
}
