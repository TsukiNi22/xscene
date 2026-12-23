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
##  @file line_state.hpp

File Description:
##  Flags of the line discipline of a pseudo terminal
\**************************************************************/

#ifndef XSCENE_PLATFORM_LINESTATE_H
    #define XSCENE_PLATFORM_LINESTATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xscene/core/macro/LineState.hpp" // xscene::macro::LineState
    #include <x/term/pty/Pty.hpp>              // x::term::Pty
    #include <optional>                        // std::optional

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// What the shell of the pseudo terminal reads with. nullopt: closed, or the system does not tell (Windows)
_nodiscard std::optional<xscene::macro::LineState> line_state(const x::term::Pty& pty);

} // namespace end

#endif /* XSCENE_PLATFORM_LINESTATE_H */
