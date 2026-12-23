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
##  @file MainWindow.hpp

File Description:
##  Window of the scenes and its tray icon
\**************************************************************/

#ifndef XSCENE_GUI_MAINWINDOW_H
    #define XSCENE_GUI_MAINWINDOW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Manager
    #include <x/ui/widgets/basics.hpp>        // x::ui::Tone
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <x/ui/tray/Tray.hpp>             // x::ui::Tray
    #include <QPlainTextEdit>                 // QPlainTextEdit
    #include <QListWidget>                    // QListWidget
    #include <QPushButton>                    // QPushButton
    #include <QCloseEvent>                    // QCloseEvent
    #include <string_view>                    // std::string_view
    #include <functional>                     // std::function
    #include <QString>                        // QString
    #include <QWidget>                        // QWidget
    #include <QAction>                        // QAction
    #include <QEvent>                         // QEvent
    #include <QLabel>                         // QLabel
    #include <memory>                         // std::unique_ptr
    #include <string>                         // std::string
    #include <thread>                         // std::jthread
    #include <vector>                         // std::vector

namespace xscene::ui::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * No signal nor slot of its own (no moc). A scene is loaded on a second thread, which only talks to the window
 * through queued calls; the actions are disabled meanwhile
*/
class MainWindow: public QWidget {
    private:
        xscene::manage::Manager& _manager;
        x::design::Texts _texts;
        QListWidget* _scenes = nullptr;
        QPlainTextEdit* _details = nullptr;
        QLabel* _title = nullptr;
        std::vector<QPushButton*> _buttons; // disabled while a scene loads
        std::unique_ptr<x::ui::Tray> _tray;
        std::vector<QAction*> _entries; // actions of the tray made from the scenes
        bool _trayShown = false;
        bool _asking = false; // an action is under way (its dialog open): no second one
        bool _loading = false; // only touched by the thread of the window
        bool _reported = false; // the lines of a load are shown: kept until another scene is chosen
        std::jthread _loader; // last member: joined first

        // ---------- Pre-Function -------- //
        void build_(void);
        void refresh_(void); // read the scenes again, the chosen one kept
        void select_(void); // details of the chosen scene
        void entries_(void); // actions of the tray
        void busy_(const bool loading);
        void help_(void); // the shortcuts of the window
        void guard_(const std::function<void(void)>& action); // a failed action is shown, the window stays
        void toast_(const QString& text, const x::ui::Tone tone); // a notification too when the window is hidden
        /* actions */
        void load_(const std::string& name);
        void loaded_(const std::string& name, const bool ok, const std::string& error);
        void snapshot_(void);
        void create_(void);
        void edit_(const std::string& name);
        void import_(void);
        void remove_(const std::string& name);

        // ------------ Function ---------- //
        _nodiscard inline QString text_(std::string_view key, const std::string& name) const {return QString::fromStdString(this->_texts.get(key, {{"name", name}}));};

    protected:
        // ---------- Pre-Function -------- //
        void closeEvent(QCloseEvent* event) override; // hidden in the tray when there is one
        void changeEvent(QEvent* event) override; // a file edited elsewhere is read again

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool showTray(void); // false: no tray on this desktop
        _nodiscard std::string chosen(void) const; // "" = none

        // ---------- Constructor --------- //
        MainWindow(xscene::manage::Manager& manager, const x::design::Texts& texts, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XSCENE_GUI_MAINWINDOW_H */
