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
##  @file AppCatalog.hpp

File Description:
##  Applications installed on the computer, read from their desktop entries
\**************************************************************/

#ifndef XSCENE_APPCATALOG_H
    #define XSCENE_APPCATALOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/app/DesktopEntry.hpp"  // xscene::app::DesktopEntry
    #include <x/app/environment.hpp>             // x::app::Environment
    #include <string_view>                       // std::string_view
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional
    #include <vector>                            // std::vector

namespace xscene::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Folders of the desktop entries, the one of the user first
_nodiscard std::vector<std::filesystem::path> application_folders(const x::app::Environment& environment, const std::filesystem::path& home);

//----------------------------------------------------------------//
/* CLASS */
/*
 * The first folder holding an id wins: a hidden entry of the user hides the one of the system
*/
class AppCatalog {
    private:
        std::vector<std::filesystem::path> _folders;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<xscene::app::DesktopEntry> read_(const std::filesystem::path& file) const;
    public:
        // ---------- Pre-Function -------- //
        // By id, with or without ".desktop", the case is ignored as a last resort
        _nodiscard std::optional<xscene::app::DesktopEntry> find(std::string_view id) const;
        // Entry whose window has this application id or class
        _nodiscard std::optional<xscene::app::DesktopEntry> findWindow(std::string_view app) const;
        _nodiscard std::vector<xscene::app::DesktopEntry> all(void) const; // one per id, sorted

        // ---------- Constructor --------- //
        explicit AppCatalog(std::vector<std::filesystem::path> folders);
};

} // namespace end

#endif /* XSCENE_APPCATALOG_H */
