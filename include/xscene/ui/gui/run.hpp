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
##  @file run.hpp

File Description:
##  Entries of the window: one per session, and the countdown of the login rules
\**************************************************************/

#ifndef XSCENE_GUI_RUN_H
    #define XSCENE_GUI_RUN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xscene/core/system/ICapture.hpp" // xscene::system::ICapture
    #include "xscene/core/manage/Manager.hpp"  // xscene::manage::Manager
    #include <filesystem>                      // std::filesystem::path
    #include <string>                          // std::string

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Until quit. Return: the exit code, KO when a window of xscene is open already (lock held on `lock`)
_nodiscard int run_window(xscene::manage::Manager& manager, const std::filesystem::path& lock, const bool background); // background: only the tray

// The countdown, then the closing popup of the login rules. Nothing shown without a rule
_nodiscard int run_login(xscene::manage::Manager& manager);

// The recording of the keys of any window, saved as the macro once agreed. Return: KO when nothing is saved
_nodiscard int run_record(xscene::manage::Manager& manager, xscene::system::ICapture& capture, xscene::system::IDesktop& desktop,
    const std::string& scene, const std::string& macro, const std::string& after);

} // namespace end

#endif /* XSCENE_GUI_RUN_H */
