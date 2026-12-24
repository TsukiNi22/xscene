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
##  @file RecordDialog.hpp

File Description:
##  Recording in any window: its indicator, then the review before it is saved
\**************************************************************/

#ifndef XSCENE_GUI_RECORDDIALOG_H
    #define XSCENE_GUI_RECORDDIALOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "xscene/core/macro/GlobalRecording.hpp" // xscene::macro::GlobalRecording, Recorder
    #include <x/design/Texts.hpp>                    // x::design::Texts
    #include <QPlainTextEdit>                        // QPlainTextEdit
    #include <QPushButton>                           // QPushButton
    #include <QDialog>                               // QDialog
    #include <QWidget>                               // QWidget
    #include <QLabel>                                // QLabel
    #include <QTimer>                                // QTimer
    #include <string>                                // std::string
    #include <vector>                                // std::vector

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * Stays above the other windows while the keys are read, and says that what is typed there is recorded: nothing tells
 * a password from the rest in another window. Stop (button or stop key) shows the steps to check and edit: accepted on
 * "Save" when each is understood, rejected on anything else. Nothing is saved here (no moc)
*/
class RecordDialog: public QDialog {
    private:
        xscene::macro::GlobalRecording& _recording;
        xscene::macro::Recorder& _recorder;
        x::design::Texts _texts;
        std::string _stopKey; // shown with the indicator
        bool _windows = false; // what is said of a secret
        std::vector<std::string> _steps; // once stopped, as edited on "Save"
        QTimer* _timer = nullptr;
        QLabel* _state = nullptr;
        QLabel* _warning = nullptr; // while recording
        QPlainTextEdit* _list = nullptr;
        QPushButton* _password = nullptr;
        QPushButton* _stop = nullptr;
        QPushButton* _save = nullptr;
        QPushButton* _cancel = nullptr;

        // ---------- Pre-Function -------- //
        void build_(void);
        void show_(void); // the indicator and the number of steps
        void poll_(void); // the keys pressed since the last time
        void review_(void); // the recording is over: its steps are shown
        void save_(void); // the edited steps are read back, a wrong one keeps the dialog open
    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::vector<std::string>& steps(void) const {return this->_steps;};

        // ---------- Constructor --------- //
        RecordDialog(xscene::macro::GlobalRecording& recording, xscene::macro::Recorder& recorder, const x::design::Texts& texts,
            const std::string& stopKey, QWidget* parent, const bool windows = false);
};

} // namespace end

#endif /* XSCENE_GUI_RECORDDIALOG_H */
