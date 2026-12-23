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
##  @file record.hpp

File Description:
##  Recording of a macro in the terminal: a shell is relayed and what is typed in it is noted
\**************************************************************/

#ifndef XSCENE_TTY_RECORD_H
    #define XSCENE_TTY_RECORD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/macro/LineState.hpp"   // xscene::macro::LineStateSource
    #include "xscene/core/macro/Recorder.hpp"    // xscene::macro::Recorder, Clock
    #include <x/term/tui/terminal/ITerminal.hpp> // x::term::ITerminal
    #include <x/term/pty/IPty.hpp>               // x::term::IPty, PtyOptions
    #include <string_view>                       // std::string_view
    #include <string>                            // std::string
    #include <chrono>                            // std::chrono::steady_clock

namespace xscene::ui::tty { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// What a person reads of a terminal output: escape sequences and control characters left out, ends of line kept
_nodiscard std::string visible_text(std::string_view output);
// The last line of the output asks for a password
_nodiscard bool asks_secret(std::string_view output);

/*
 * Ctrl+] or the end of the shell stops. A secret is not kept: what is typed while lineState says the terminal hides it,
 * else (ssh, sudo -S, Windows) after a password prompt or without being shown. What the terminal answers to the
 * programs is not a step. Throws when the terminal cannot be taken or the shell cannot start
*/
void record_terminal(x::term::ITerminal& terminal, x::term::IPty& pty, xscene::macro::Recorder& recorder, x::term::PtyOptions shell,
    const xscene::macro::LineStateSource& lineState, const xscene::macro::Clock& now = std::chrono::steady_clock::now);

} // namespace end

#endif /* XSCENE_TTY_RECORD_H */
