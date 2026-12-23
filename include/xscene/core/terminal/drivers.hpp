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
##  @file drivers.hpp

File Description:
##  Known terminals and how each one is asked to open a window
\**************************************************************/

#ifndef XSCENE_DRIVERS_H
    #define XSCENE_DRIVERS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include <x/desktop/session.hpp>            // x::desktop::Compositor
    #include <string_view>                      // std::string_view
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::terminal { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Driver {
    std::string_view name; // of a scene file and of the settings
    std::string_view program;
    std::string_view app; // application id of its windows
    std::vector<std::string_view> head; // first arguments
    std::string_view folder; // flag of the start folder, glued to the value when it ends with '=', "" = none
    std::string_view title; // flag of the title, same rule
    std::string_view titlePrefix; // before the title in its value (konsole)
    std::string_view command; // flag before the command to run, "" = the command is appended
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard const std::vector<xscene::terminal::Driver>& drivers(void); // most preferred first
_nodiscard const xscene::terminal::Driver* find_driver(std::string_view name); // nullptr: unknown

// Arguments of one window, the program first. An empty command opens the shell of the terminal
_nodiscard std::vector<std::string> driver_argv(const xscene::terminal::Driver& driver, const std::string& folder, const std::string& title, const std::vector<std::string>& command);

// Command of a pane: the lines typed in a shell that stays open after them. Empty when there is nothing to run
_nodiscard std::vector<std::string> pane_command(const std::string& shell, const std::vector<std::string>& run, const bool windows);

/*
 * First installed driver among the wanted ones, then those of the desktop, then any.
 * nullptr when no known terminal is installed
*/
_nodiscard const xscene::terminal::Driver* choose_driver(const std::vector<std::string>& wanted, const x::desktop::Compositor compositor, const xscene::system::ILauncher& launcher);

} // namespace end

#endif /* XSCENE_DRIVERS_H */
