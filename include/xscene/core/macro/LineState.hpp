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
##  @file LineState.hpp

File Description:
##  How the terminal of a recorded shell reads what is typed
\**************************************************************/

#ifndef XSCENE_LINESTATE_H
    #define XSCENE_LINESTATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <functional>      // std::function
    #include <optional>        // std::optional

namespace xscene::macro { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// The flags of the line discipline: what the program which reads asked for
struct LineState {
    bool echo = true; // ECHO: what is typed is shown
    bool canonical = true; // ICANON: read line by line, false: the program edits it (a shell, ssh)

    // ------------ Function ---------- //
    // A line read and not shown: a password. A program which edits its line shows it itself
    _nodiscard inline bool secret(void) const {return !this->echo && this->canonical;};
};

//----------------------------------------------------------------//
/* TYPEDEF */
using LineStateSource = std::function<std::optional<xscene::macro::LineState>(void)>; // nullopt: not known

} // namespace end

#endif /* XSCENE_LINESTATE_H */
