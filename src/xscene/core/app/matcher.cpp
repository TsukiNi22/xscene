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
##  @file matcher.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/app/matcher.hpp"
#include <x/app/text.hpp>
#include <string_view>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

// Last part of a dotted id
static std::string_view tail(std::string_view id)
{
    const std::size_t dot = id.rfind('.');
    return dot == std::string_view::npos ? id : id.substr(dot + 1);
}

bool xscene::app::same_app(std::string_view window, const std::vector<std::string>& names)
{
    const std::string app = x::app::lower(window);

    if (app.empty()) return false;
    return std::ranges::any_of(names, [&app](const std::string& name) {
        const std::string wanted = x::app::lower(name);
        return !wanted.empty() && (app == wanted || tail(app) == wanted || app == tail(wanted));
    });
}

std::optional<xscene::system::Window> xscene::app::find_window(const std::vector<xscene::system::Window>& windows, const xscene::app::WindowCriteria& criteria, const std::set<std::uint64_t>& taken)
{
    std::optional<xscene::system::Window> named;

    for (const xscene::system::Window& window: windows) {
        if (taken.contains(window.id)) continue;
        if (window.pid != 0 && std::ranges::find(criteria.pids, window.pid) != criteria.pids.end()) return window;
    }
    for (const xscene::system::Window& window: windows) {
        if (taken.contains(window.id) || !xscene::app::same_app(window.app, criteria.names)) continue;
        if (criteria.title.empty() || window.title.find(criteria.title) != std::string::npos) return window;
        if (!named.has_value()) named = window;
    }
    return named;
}
