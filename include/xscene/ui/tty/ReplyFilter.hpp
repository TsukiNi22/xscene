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
##  @file ReplyFilter.hpp

File Description:
##  Answers of the terminal taken out of what is typed
\**************************************************************/

#ifndef XSCENE_REPLYFILTER_H
    #define XSCENE_REPLYFILTER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <cstddef>         // std::size_t
    #include <string>          // std::string

namespace xscene::ui::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * A terminal answers the programs on their input: nobody typed that. The string replies (OSC, DCS, APC) and the
 * cursor position are taken out before the bytes are read as keys, which would give them as Alt keys, characters or
 * F3. The other reports (device attributes, focus, mouse) give no key to begin with
*/
class ReplyFilter {
    private:
        std::string _held; // start of a sequence not finished
        std::string _shown; // end of the output, a question may be cut between two reads
        std::size_t _questions = 0; // cursor positions asked, without answer yet

        // ---------- Pre-Function -------- //
        _nodiscard std::size_t sequence_(std::string_view bytes, std::string& typed); // bytes done with, 0: more needed
        _nodiscard std::size_t control_(std::string_view bytes, std::string& typed); // "ESC ["
        _nodiscard bool position_(std::string_view body); // of "ESC [ body R"

    public:
        // ---------- Pre-Function -------- //
        void shown(std::string_view output); // written by the shell: what it asks the terminal
        _nodiscard std::string feed(std::string_view input); // what is left of it, to read as keys
        _nodiscard std::string release(void); // no end came: what is held was typed, nothing of a long one

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool holding(void) const {return !this->_held.empty();};
        _nodiscard inline bool lone(void) const    {return this->_held.size() == 1;}; // the Escape key
};

} // namespace end

#endif /* XSCENE_REPLYFILTER_H */
