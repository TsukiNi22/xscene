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
    #include <utils/utils.hpp>                // _nodiscard
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Manager
    #include <filesystem>                     // std::filesystem::path

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Until quit. Return: the exit code, KO when a window of xscene is open already (lock held on `lock`)
_nodiscard int run_window(xscene::manage::Manager& manager, const std::filesystem::path& lock, const bool background); // background: only the tray

// The countdown, then the closing popup of the login rules. Nothing shown without a rule
_nodiscard int run_login(xscene::manage::Manager& manager);

} // namespace end

#endif /* XSCENE_GUI_RUN_H */
