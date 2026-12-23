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
##  @file Settings.hpp

File Description:
##  Settings of the application (settings.toml)
\**************************************************************/

#ifndef XSCENE_SETTINGS_H
    #define XSCENE_SETTINGS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xscene::settings { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Settings {
    std::string terminal; // driver, "" = the one of the desktop
    std::string theme = "system"; // "system" | "dark" | "light"
    std::vector<std::string> keep; // apps a scene never closes
    std::vector<std::string> protect; // processes never closed nor forced
    int windowTimeout = 15; // seconds waited for a window
    int closeTimeout = 10; // seconds given to an application to close
    bool autoSnapshot = false;
    int snapshotInterval = 5; // minutes
    std::vector<std::string> loginClose; // apps closed when the session opens
    int loginDelay = 15; // seconds during which it can be cancelled
    std::string stopKey = "ctrl+alt+end"; // ends a recording made in any window
    bool operator==(const Settings&) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Missing file or key: the default value. Throws Parser on an invalid file
_nodiscard xscene::settings::Settings load_settings(const std::filesystem::path& file);
// Comments and unknown keys of the file are kept
void save_settings(const std::filesystem::path& file, const xscene::settings::Settings& settings);

} // namespace end

#endif /* XSCENE_SETTINGS_H */
