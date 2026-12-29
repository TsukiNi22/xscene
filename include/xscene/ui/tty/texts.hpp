/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file texts.hpp

File Description:
##  Texts of the terminal interface
\**************************************************************/

#ifndef XSCENE_TTY_TEXTS_H
    #define XSCENE_TTY_TEXTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include <x/design/Texts.hpp> // x::design::Texts, Language

namespace xscene::ui::tty { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The common texts and those of the terminal interface ("tty.*")
_nodiscard x::design::Texts tty_texts(const x::design::Language language);

} // namespace end

#endif /* XSCENE_TTY_TEXTS_H */
