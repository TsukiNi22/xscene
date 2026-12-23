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
##  @file texts.hpp

File Description:
##  Texts of the window and the tray, in English and French
\**************************************************************/

#ifndef XSCENE_GUI_TEXTS_H
    #define XSCENE_GUI_TEXTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include <x/design/Texts.hpp> // x::design::Texts, Language

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The common texts and those of xscene ("gui.*")
_nodiscard x::design::Texts gui_texts(const x::design::Language language);

} // namespace end

#endif /* XSCENE_GUI_TEXTS_H */
