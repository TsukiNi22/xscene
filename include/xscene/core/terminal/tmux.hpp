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
##  @file tmux.hpp

File Description:
##  tmux session of a terminal: its tabs, splits and resume
\**************************************************************/

#ifndef XSCENE_TMUX_H
    #define XSCENE_TMUX_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include "xscene/core/scene/Scene.hpp"      // xscene::scene::Terminal
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::terminal { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string session_name(std::string_view scene, const std::size_t index); // index from 0
_nodiscard bool session_exists(xscene::system::ILauncher& launcher, const std::string& session);
_nodiscard bool session_attached(xscene::system::ILauncher& launcher, const std::string& session); // a terminal shows it
_nodiscard std::vector<std::string> attach_command(const std::string& session);

/*
 * New detached session with every tab and split of the terminal; each split divides the pane before it.
 * The commands are typed in the shells of the panes. Throws Process, the unfinished session is removed
*/
void create_session(xscene::system::ILauncher& launcher, const std::string& session, const xscene::scene::Terminal& terminal, const std::filesystem::path& home);

} // namespace end

#endif /* XSCENE_TMUX_H */
