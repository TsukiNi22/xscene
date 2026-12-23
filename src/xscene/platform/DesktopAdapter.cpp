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
##  @file DesktopAdapter.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/platform/DesktopAdapter.hpp"
#include <x/desktop/session.hpp>
#include <optional>
#include <cstdint>
#include <string>
#include <vector>

x::desktop::WindowsOptions xscene::platform::windows_options(void)
{
    x::desktop::WindowsOptions options;
    options.shell.path = "/io/github/tsukini22/xscene";
    options.shell.interface = "io.github.tsukini22.xscene.Shell1";
    return options;
}

xscene::platform::DesktopAdapter::DesktopAdapter(const x::desktop::WindowsOptions& options)
: _windows{x::desktop::create_windows(options, this->_error)}
{
    /* Nothing */
}

std::vector<xscene::system::Window> xscene::platform::DesktopAdapter::list(void)
{
    std::vector<xscene::system::Window> windows;

    if (!this->_windows) return windows;
    const std::optional<std::uint64_t> focused = this->_windows->focused();
    for (const x::desktop::WindowInfo& info: this->_windows->list())
        windows.push_back({info.id, info.app, info.title, info.pid, info.frame, info.workspace, focused == info.id});
    return windows;
}
