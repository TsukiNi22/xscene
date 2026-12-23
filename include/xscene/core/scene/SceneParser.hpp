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
##  @file SceneParser.hpp

File Description:
##  Scene from the values of its TOML file and back
\**************************************************************/

#ifndef XSCENE_SCENEPARSER_H
    #define XSCENE_SCENEPARSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/scene/Scene.hpp"      // xscene::scene::Scene
    #include <x/app/settings/access.hpp>        // x::app::Value
    #include <string>                           // std::string

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Unknown keys are ignored, a wrong type throws Parser with the path of the key ("app[0].urls: ...")
_nodiscard xscene::scene::Scene parse_scene(const x::app::Value& root);

// Write the scene into the values of a file: keys of the scene replaced, unknown keys kept
void write_scene(const xscene::scene::Scene& scene, x::app::Value& root);

_nodiscard inline std::string split_name(const xscene::scene::SplitDirection direction) {return (direction == xscene::scene::SplitDirection::Down ? "down" : "right");}; // "right", "down"

} // namespace end

#endif /* XSCENE_SCENEPARSER_H */
