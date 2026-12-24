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
##  @file Recorder.hpp

File Description:
##  What is typed during a recording, as the steps of a written macro
\**************************************************************/

#ifndef XSCENE_RECORDER_H
    #define XSCENE_RECORDER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <functional>      // std::function
    #include <cstddef>         // std::size_t
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <chrono>          // std::chrono::milliseconds

namespace xscene::macro { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Clock = std::function<std::chrono::steady_clock::time_point(void)>; // of the pauses, given for the tests

//----------------------------------------------------------------//
/* CLASS */
/*
 * Characters become "text:" steps, the other keys their names, pauses between them "wait:" steps. A secret is never
 * kept: it is replaced by a "secret:" step, read in the keyring when the macro is played
*/
class Recorder {
    private:
        std::string _prefix; // of the names of the secrets
        std::vector<std::string> _steps;
        std::string _text; // typed, not a step yet
        std::string _window; // of the last "window:" step
        std::size_t _secrets = 0;
        bool _concealed = false; // what is typed is a secret
        bool _typed = false; // something of this secret was typed

        // ---------- Pre-Function -------- //
        void flush_(void); // the typed text becomes a step
        void end_secret_(void);
    public:
        // ---------- Pre-Function -------- //
        void text(std::string_view typed); // UTF-8, without control characters
        void key(const std::string& combination); // "enter", "ctrl+c"
        void pause(const std::chrono::milliseconds time); // nothing typed during this time
        void window(const std::string& app); // the keys go to this application now
        void conceal(void); // what is typed next is a secret, until enter or tab
        void drop(void); // what was typed since the last key is a secret: nothing of it stays
        _nodiscard std::vector<std::string> finish(void); // the steps, the recorder is empty after

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool concealing(void) const  {return this->_concealed;};
        _nodiscard inline std::size_t size(void) const {return this->_steps.size() + (this->_text.empty() ? 0 : 1);};

        // ---------- Constructor --------- //
        explicit Recorder(std::string_view owner); // names the secrets: "<owner>.password1"
};

} // namespace end

#endif /* XSCENE_RECORDER_H */
