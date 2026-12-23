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
##  @file line_state.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "xscene/platform/line_state.hpp"
#include <optional>
#include <cstdint>

_nodiscard std::optional<xscene::macro::LineState> xscene::platform::line_state(const x::term::Pty& pty)
{
    const std::intptr_t fd = pty.handle(); // the master: it tells the flags of the other side
    struct termios state{};

    if (fd < 0 || utils::platform::tcgetattr(static_cast<int>(fd), &state) != 0) return std::nullopt;
    return xscene::macro::LineState{(state.c_lflag & ECHO) != 0, (state.c_lflag & ICANON) != 0};
}
