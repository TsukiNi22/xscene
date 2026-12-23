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
##  Entry of the window: one per session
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

} // namespace end

#endif /* XSCENE_GUI_RUN_H */
