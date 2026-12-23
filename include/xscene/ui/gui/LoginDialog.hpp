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
##  @file LoginDialog.hpp

File Description:
##  Countdown of the login rules: closed now, at the end of the delay, or not at all
\**************************************************************/

#ifndef XSCENE_GUI_LOGINDIALOG_H
    #define XSCENE_GUI_LOGINDIALOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Manager
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <QDialog>                        // QDialog
    #include <QWidget>                        // QWidget
    #include <QLabel>                         // QLabel

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * Counts the delay of the login rules down. Accepted: at its end or on "Close now".
 * Rejected: "Cancel", the window closed or "xscene login cancel". Nothing is closed here (no moc)
*/
class LoginDialog: public QDialog {
    private:
        xscene::manage::Manager& _manager;
        x::design::Texts _texts;
        QLabel* _summary = nullptr;
        int _left = 0; // seconds

        // ---------- Pre-Function -------- //
        void build_(void);
        void tick_(void); // one second passed
        void show_(void); // the seconds left
    public:
        // ---------- Constructor --------- //
        LoginDialog(xscene::manage::Manager& manager, const x::design::Texts& texts, QWidget* parent);
};

} // namespace end

#endif /* XSCENE_GUI_LOGINDIALOG_H */
