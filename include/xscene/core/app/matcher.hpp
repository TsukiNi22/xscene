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
##  @file matcher.hpp

File Description:
##  Finds the window of what was just started
\**************************************************************/

#ifndef XSCENE_MATCHER_H
    #define XSCENE_MATCHER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/SystemType.hpp" // xscene::system::Window
    #include <string_view>                       // std::string_view
    #include <optional>                          // std::optional
    #include <cstdint>                           // std::uint64_t
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    #include <set>                               // std::set

namespace xscene::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct WindowCriteria {
    std::vector<std::string> names; // application ids and classes
    std::vector<long long> pids; // of the started programs
    std::string title; // "" = any
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Same id or class, or its last part ("org.gnome.Nautilus" = "nautilus"), case ignored
_nodiscard bool same_app(std::string_view window, const std::vector<std::string>& names);

/*
 * Window matching the criteria, never one of the taken ones.
 * By pid first, then by application (with the title when given), then by application alone
*/
_nodiscard std::optional<xscene::system::Window> find_window(const std::vector<xscene::system::Window>& windows, const xscene::app::WindowCriteria& criteria, const std::set<std::uint64_t>& taken);

} // namespace end

#endif /* XSCENE_MATCHER_H */
