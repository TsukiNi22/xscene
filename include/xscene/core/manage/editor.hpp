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
##  @file editor.hpp

File Description:
##  Editor of the user
\**************************************************************/

#ifndef XSCENE_EDITOR_H
    #define XSCENE_EDITOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include <x/app/environment.hpp>            // x::app::Environment
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::manage { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// $VISUAL, $EDITOR, else the first editor installed. Empty: none found
_nodiscard std::vector<std::string> editor_command(const x::app::Environment& environment, const xscene::system::ILauncher& launcher, const bool windows);

} // namespace end

#endif /* XSCENE_EDITOR_H */
