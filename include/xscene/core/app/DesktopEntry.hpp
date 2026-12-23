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
##  @file DesktopEntry.hpp

File Description:
##  Desktop entry of an application: its file read, its command built
\**************************************************************/

#ifndef XSCENE_DESKTOPENTRY_H
    #define XSCENE_DESKTOPENTRY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <optional>        // std::optional
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xscene::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct DesktopEntry {
    std::string id; // file name without ".desktop"
    std::string file;
    std::string name;
    std::string exec;
    std::string wmClass; // StartupWMClass
    std::string folder; // Path
    bool hidden = false; // Hidden=true: removed by the user
    bool noDisplay = false; // not in the menus
    bool terminal = false; // runs inside a terminal
    bool autostart = true; // X-GNOME-Autostart-enabled
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Group [Desktop Entry] of the file. nullopt: not an application (a hidden file needs no type, it hides another one)
_nodiscard std::optional<xscene::app::DesktopEntry> parse_desktop_entry(std::string_view id, std::string_view content);

// Arguments of an Exec line, quotes removed, field codes kept
_nodiscard std::vector<std::string> split_exec(std::string_view exec);

/*
 * Commands which open the items (files and URLs) with the entry: one in general,
 * one per item when the entry takes a single one (%f, %u). Without field code the items are appended
*/
_nodiscard std::vector<std::vector<std::string>> exec_commands(const xscene::app::DesktopEntry& entry, const std::vector<std::string>& items);

} // namespace end

#endif /* XSCENE_DESKTOPENTRY_H */
