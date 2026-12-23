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
##  @file Player.hpp

File Description:
##  Replay of a written macro, only in the window it is meant for
\**************************************************************/

#ifndef XSCENE_PLAYER_H
    #define XSCENE_PLAYER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/IKeyboard.hpp"  // xscene::system::IKeyboard
    #include "xscene/core/system/ILauncher.hpp"  // xscene::system::ILauncher
    #include "xscene/core/system/IDesktop.hpp"   // xscene::system::IDesktop
    #include "xscene/core/apply/ApplyType.hpp"   // xscene::apply::ItemReport, Sleep
    #include "xscene/core/scene/Scene.hpp"       // xscene::scene::Macro
    #include "xscene/core/macro/Step.hpp"        // xscene::macro::Step
    #include <optional>                          // std::optional
    #include <cstdint>                           // std::uint64_t
    #include <string>                            // std::string
    #include <chrono>                            // std::chrono::milliseconds

namespace xscene::macro { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct PlayerContext {
    xscene::system::IDesktop& desktop;
    xscene::system::IKeyboard& keyboard;
    xscene::system::ILauncher& launcher;
    xscene::apply::Sleep sleep;
};

struct PlayerOptions {
    std::chrono::milliseconds timeout = std::chrono::seconds(15); // waited for a window and its focus
    std::string shell = "/bin/sh"; // of "run:"
    bool windows = false;
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * Nothing is typed without a window: the one the macro comes after, or the one of its last "window:" step.
 * It is activated once; when the focus leaves it, the macro stops
*/
class Player {
    private:
        xscene::macro::PlayerContext _context;
        xscene::macro::PlayerOptions _options;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::uint64_t> wait_(const std::string& name);
        _nodiscard bool focused_(const std::uint64_t window);
        _nodiscard bool focus_(const std::uint64_t window); // activate and wait for it
        _nodiscard std::string type_(const std::string& text, const std::uint64_t window); // "" = typed
        _nodiscard std::string send_(const xscene::macro::Step& step, const std::uint64_t window); // "" = sent
    public:
        // ---------- Pre-Function -------- //
        // window: of the item the macro comes after. Never throws for a failed step
        _nodiscard xscene::apply::ItemReport play(const xscene::scene::Macro& macro, const std::optional<std::uint64_t> window);

        // ---------- Constructor --------- //
        Player(xscene::macro::PlayerContext context, xscene::macro::PlayerOptions options);
};

} // namespace end

#endif /* XSCENE_PLAYER_H */
