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
##  @file Tty.hpp

File Description:
##  Scenes in the terminal
\**************************************************************/

#ifndef XSCENE_TTY_H
    #define XSCENE_TTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                      // _nodiscard
    #include "xscene/core/manage/Manager.hpp"       // xscene::manage::Manager, Review
    #include <x/term/tui/terminal/capabilities.hpp> // x::term::Capabilities
    #include <x/term/tui/terminal/ITerminal.hpp>    // x::term::ITerminal
    #include <x/term/tui/widget/TextField.hpp>      // x::term::TextField
    #include <x/term/tui/widget/Dialog.hpp>         // x::term::Dialog
    #include <x/term/tui/widget/List.hpp>           // x::term::List
    #include <x/term/tui/theme/Theme.hpp>           // x::term::Theme, Tone
    #include <x/term/tui/input/Key.hpp>             // x::term::Event
    #include <x/term/grid/Grid.hpp>                 // x::term::Grid, Point, Rect
    #include <x/design/Texts.hpp>                   // x::design::Texts, Language
    #include <functional>                           // std::function
    #include <optional>                             // std::optional
    #include <string>                               // std::string
    #include <thread>                               // std::jthread
    #include <vector>                               // std::vector
    #include <atomic>                               // std::atomic
    #include <mutex>                                // std::mutex

namespace xscene::ui::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * The list of the scenes and what the chosen one does. A scene is loaded on a second thread:
 * the interface stays drawn, its keys but the moves and the reading are ignored meanwhile
*/
class Tty {
    private:
        enum class Question {None, Approve, Remove, Create, Snapshot, Replace, CloseOthers, Close, Force, Restore, Help};

        xscene::manage::Manager& _manager;
        x::term::Theme _theme;
        x::design::Texts _texts;
        x::term::List _list;
        std::vector<std::string> _all; // every scene
        std::vector<std::string> _names; // those the filter keeps: what the list shows
        x::term::TextField _filter;
        bool _filtering = false; // the filter is typed
        bool _focus = false; // the arrows read the details
        x::term::Rect _detailsArea; // of the last draw
        std::size_t _scroll = 0; // first line of the details shown
        bool _follow = false; // the end of a load stays visible until the details are scrolled
        std::vector<std::string> _details; // lines of the chosen scene, or of the last load
        std::string _detailsTitle;
        std::optional<x::term::Dialog> _dialog;
        Question _question = Question::None;
        xscene::manage::Review _review; // the scene asked about
        std::string _taken; // name of the snapshot that would replace a scene, or of the scene to load
        std::vector<xscene::apply::Target> _closing; // asked about
        std::vector<xscene::apply::Target> _left; // still open after a closing
        std::string _status;
        x::term::Tone _tone = x::term::Tone::Muted;
        std::string _edit; // scene to open in the editor once the terminal is given back
        std::function<void(void)> _wake; // redraw asked by the loading thread
        bool _done = false;
        std::atomic<bool> _loading = false;
        std::mutex _lock; // _details, _left, _status and _tone while the second thread works
        std::jthread _loader; // last member: joined first

        // ---------- Pre-Function -------- //
        void say_(const std::string& status, const x::term::Tone tone);
        void select_(void); // details of the chosen scene
        /* actions */
        void key_(const x::term::Event& event);
        bool typing_(const x::term::Event& event); // a key of the filter
        bool scroll_(const x::term::Event& event); // a key or the wheel reading the details
        void filter_(void); // the names shown, the chosen one kept
        void reveal_(const std::string& name); // shown and chosen, the filter cleared
        void quit_(void);
        void help_(void);
        void answer_(const x::term::Event& event);
        void ask_(void); // load the chosen scene, asking to approve it first when needed
        void others_(const std::string& name); // ask about the other applications, then load
        void load_(const std::string& name, const std::vector<xscene::apply::Target>& closing = {});
        void restore_(void);
        void close_(void); // ask about what the chosen scene opened
        // One action at a time on the second thread, its exception shown
        void work_(const std::string& status, std::function<void(void)> action);
        // On the second thread: ask them to close. Return: how many are left open
        _nodiscard std::size_t closeNow_(const std::vector<xscene::apply::Target>& targets);
        void forceNow_(const std::vector<xscene::apply::Target>& targets);
        void report_(const xscene::apply::ItemReport& item); // a line of a load
        void snapshot_(const std::string& name, const bool overwrite); // what is open now, saved

        // ------------ Function ---------- //
        _nodiscard inline std::string chosen_(void) const {return this->_names.empty() ? std::string() : this->_names[this->_list.selected()];}; // "" = none

    public:
        // ---------- Pre-Function -------- //
        void refresh(void); // read the scenes again
        void offerRestore(void); // the automatic snapshot of before the restart, asked once
        void handle(const x::term::Event& event);
        std::optional<x::term::Point> draw(x::term::Grid& grid);
        // Until quit: the loop of the terminal, left while the editor runs
        void run(x::term::ITerminal& terminal, const x::term::Capabilities& capabilities);

        // ------------ Function ---------- //
        inline void wait(void) {if (this->_loader.joinable()) this->_loader.join();}; // end of the loading
        /* getter */
        _nodiscard inline bool done(void) const                  {return this->_done;};
        _nodiscard inline const std::string& editing(void) const {return this->_edit;};

        // ---------- Constructor --------- //
        Tty(xscene::manage::Manager& manager, const x::term::Theme& theme, const x::design::Language language = x::design::Language::En);
};

} // namespace end

#endif /* XSCENE_TTY_H */
