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
##  @file review.hpp

File Description:
##  Window showing what a scene would do, before it is approved
\**************************************************************/

#ifndef XSCENE_GUI_REVIEW_H
    #define XSCENE_GUI_REVIEW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Review
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <QWidget>                        // QWidget

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// True once approved; every line is wrapped, nothing is hidden past an edge; Cancel has the focus
_nodiscard bool ask_approval(QWidget* parent, const x::design::Texts& texts, const xscene::manage::Review& review);

} // namespace end

#endif /* XSCENE_GUI_REVIEW_H */
