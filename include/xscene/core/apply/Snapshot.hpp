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
##  @file Snapshot.hpp

File Description:
##  Current state of the desktop as a scene
\**************************************************************/

#ifndef XSCENE_SNAPSHOT_H
    #define XSCENE_SNAPSHOT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "xscene/core/system/IProcesses.hpp"  // xscene::system::IProcesses
    #include "xscene/core/system/IDesktop.hpp"    // xscene::system::IDesktop
    #include "xscene/core/app/AppCatalog.hpp"     // xscene::app::AppCatalog
    #include "xscene/core/scene/Scene.hpp"        // xscene::scene::Scene
    #include <filesystem>                         // std::filesystem::path
    #include <string>                             // std::string

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct SnapshotContext {
    xscene::system::IDesktop& desktop;
    const xscene::system::IProcesses& processes;
    const xscene::app::AppCatalog& catalog;
    std::filesystem::path home;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/*
 * One terminal or application per window, with its folder, tmux session, files, URLs and position.
 * The commands running in the terminals are not saved: they may hold secrets and replaying them may harm.
 * Throws InvalidArgument when the windows of the desktop cannot be listed
*/
_nodiscard xscene::scene::Scene take_snapshot(const xscene::apply::SnapshotContext& context, const std::string& name);

} // namespace end

#endif /* XSCENE_SNAPSHOT_H */
