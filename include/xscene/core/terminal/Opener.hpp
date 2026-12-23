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
##  @file Opener.hpp

File Description:
##  Opens the terminals of a scene: planned first, then started
\**************************************************************/

#ifndef XSCENE_OPENER_H
    #define XSCENE_OPENER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include "xscene/core/scene/Scene.hpp"      // xscene::scene::Scene
    #include <x/desktop/session.hpp>            // x::desktop::Compositor
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::terminal { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct OpenerOptions {
    std::vector<std::string> preferred; // drivers wanted by the user, best first
    std::string shell = "/bin/sh";
    std::filesystem::path home;
    x::desktop::Compositor compositor = x::desktop::Compositor::Unknown;
    bool windows = false;
};

struct TerminalWindow {
    xscene::system::Launch launch;
    std::string app; // application id its window will have
    std::string title; // "" = whatever the terminal shows
};

struct TerminalPlan {
    std::string session; // tmux session, "" = none
    std::vector<xscene::terminal::TerminalWindow> windows;
    std::vector<std::string> notes; // what is not done as written
    std::string error; // "" = can be opened
};

struct OpenResult {
    bool opened = false; // false: already shown by a terminal
    std::vector<long long> pids; // one per window of the plan
};

//----------------------------------------------------------------//
/* CLASS */
class Opener {
    private:
        xscene::system::ILauncher& _launcher;
        xscene::terminal::OpenerOptions _options;
    public:
        // ---------- Pre-Function -------- //
        // Nothing is started: index is the one of the terminal in the scene
        _nodiscard xscene::terminal::TerminalPlan plan(const xscene::scene::Scene& scene, const std::size_t index) const;
        // Create the tmux session when there is none, then open the windows. Throws Process
        xscene::terminal::OpenResult open(const xscene::scene::Terminal& terminal, const xscene::terminal::TerminalPlan& plan);

        // ---------- Constructor --------- //
        Opener(xscene::system::ILauncher& launcher, xscene::terminal::OpenerOptions options);
};

} // namespace end

#endif /* XSCENE_OPENER_H */
