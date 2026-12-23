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
##  @file resolve.hpp

File Description:
##  Turns an application of a scene into the programs to start
\**************************************************************/

#ifndef XSCENE_RESOLVE_H
    #define XSCENE_RESOLVE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include "xscene/core/app/AppCatalog.hpp"   // xscene::app::AppCatalog
    #include "xscene/core/scene/Scene.hpp"      // xscene::scene::App
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct AppPlan {
    std::vector<xscene::system::Launch> launches;
    std::vector<std::string> names; // application ids and classes its windows can have
    std::string error; // "" = can be started
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The id is a desktop entry, else a program. Nothing is started
_nodiscard xscene::app::AppPlan plan_app(const xscene::scene::App& app, const xscene::app::AppCatalog& catalog, const xscene::system::ILauncher& launcher, const std::filesystem::path& home);

} // namespace end

#endif /* XSCENE_RESOLVE_H */
