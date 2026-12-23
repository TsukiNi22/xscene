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
##  @file ClosingDialog.hpp

File Description:
##  Closing popup: what is still open, forced only by a click
\**************************************************************/

#ifndef XSCENE_GUI_CLOSINGDIALOG_H
    #define XSCENE_GUI_CLOSINGDIALOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "xscene/core/apply/Closer.hpp" // xscene::apply::Closer, Target
    #include <x/design/Texts.hpp>           // x::design::Texts
    #include <QPushButton>                  // QPushButton
    #include <QDialog>                      // QDialog
    #include <QWidget>                      // QWidget
    #include <cstddef>                      // std::size_t
    #include <QLabel>                       // QLabel
    #include <QTimer>                       // QTimer
    #include <vector>                       // std::vector

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * Asks the targets to close when built, then looks at what is left until everything is gone (accepted)
 * or the user cancels (rejected). No signal of its own (no moc)
*/
class ClosingDialog: public QDialog {
    private:
        xscene::apply::Closer _closer;
        std::vector<xscene::apply::Target> _left;
        std::size_t _asked = 0;
        x::design::Texts _texts;
        QLabel* _summary = nullptr;
        QLabel* _list = nullptr;
        QTimer* _timer = nullptr;

        // ---------- Pre-Function -------- //
        void build_(void);
        void show_(void); // the numbers and what is left, accepted when nothing is
        void force_(void); // the click on "Force"
    public:
        // ---------- Constructor --------- //
        // The closing is already agreed: the targets are asked to close
        ClosingDialog(xscene::apply::Closer closer, const std::vector<xscene::apply::Target>& targets, const x::design::Texts& texts, QWidget* parent);
};

} // namespace end

#endif /* XSCENE_GUI_CLOSINGDIALOG_H */
