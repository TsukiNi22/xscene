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
##  @file Protected.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/Protected.hpp"
#include "xscene/core/app/matcher.hpp"
#include <x/app/text.hpp>
#include <string_view>
#include <algorithm>
#include <string>
#include <vector>
#include <array>
#include <map>

/* Application ids, classes and programs of the shells of the desktops */
static constexpr std::array<std::string_view, 16> SHELLS = {
    "gnome-shell", "org.gnome.Shell", "plasmashell", "org.kde.plasmashell", "kwin_wayland", "kwin_x11", "kwin",
    "xfce4-panel", "xfdesktop", "cinnamon", "mate-panel", "sway", "swaybar", "waybar", "Hyprland", "explorer"
};

// Programs which are never closed, whatever the settings say
static constexpr std::array<std::string_view, 2> OWN = {"xscene", "xcluster"};

bool xscene::apply::is_desktop_shell(std::string_view app)
{
    const std::string name = x::app::lower(app);

    return std::ranges::any_of(SHELLS, [&name](const std::string_view shell) {return name == x::app::lower(shell);});
}

// xscene, xcluster and the programs of their families ("xcluster-run")
static bool is_own(std::string_view name)
{
    const std::string lower = x::app::lower(name);

    return std::ranges::any_of(OWN, [&lower](const std::string_view own) {
        return lower == own || lower.starts_with(std::string(own) + "-") || lower.ends_with("." + std::string(own));
    });
}

xscene::apply::Protected::Protected(const std::vector<xscene::system::Process>& processes, const long long self, const std::vector<std::string>& names, const std::vector<long long>& hosts)
{
    std::map<long long, long long> parents;
    std::vector<long long> roots = {self};

    roots.insert(roots.end(), hosts.begin(), hosts.end());

    for (const std::string& name: names)
        this->_names.push_back(x::app::lower(name));
    for (const xscene::system::Process& process: processes) {
        parents[process.pid] = process.parent;
        if (is_own(process.name)) roots.push_back(process.pid);
    }
    // Closing a parent closes what it hosts
    for (long long pid: roots) {
        while (pid > 1 && this->_pids.insert(pid).second) {
            const auto it = parents.find(pid);
            pid = it == parents.end() ? 0 : it->second;
        }
    }
}

bool xscene::apply::Protected::window(const xscene::system::Window& window) const
{
    if (window.pid != 0 && this->_pids.contains(window.pid)) return true;
    if (xscene::apply::is_desktop_shell(window.app) || is_own(window.app)) return true;
    return xscene::app::same_app(window.app, this->_names);
}

bool xscene::apply::Protected::process(const xscene::system::Process& process) const
{
    if (process.pid <= 1 || this->_pids.contains(process.pid)) return true;
    if (xscene::apply::is_desktop_shell(process.name) || is_own(process.name)) return true;
    return xscene::app::same_app(process.name, this->_names);
}
