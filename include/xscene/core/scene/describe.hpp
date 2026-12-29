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
##  @file describe.hpp

File Description:
##  Readable form of a scene: everything it would run, shown before it is approved
\**************************************************************/

#ifndef XSCENE_DESCRIBE_H
    #define XSCENE_DESCRIBE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "xscene/core/scene/Scene.hpp" // xscene::scene::Scene
    #include <x/design/Texts.hpp>          // x::design::Language
    #include <string_view>                 // std::string_view
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Control characters written as \xNN: a scene from elsewhere cannot hide a command from the terminal
_nodiscard std::string printable(std::string_view text);

// One line per thing the scene opens, runs or types, in the words of the interface showing it
_nodiscard std::vector<std::string> describe_scene(const xscene::scene::Scene& scene, const x::design::Language language = x::design::Language::En);

} // namespace end

#endif /* XSCENE_DESCRIBE_H */
