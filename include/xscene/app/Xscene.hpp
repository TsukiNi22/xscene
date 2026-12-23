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
##  @file Xscene.hpp

File Description:
##  The application: the arguments, the parts of this computer and the interface asked
\**************************************************************/

#ifndef XSCENE_XSCENE_H
    #define XSCENE_XSCENE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Arguments
    #define _Attribute
    #define _Exception
    #include <utils/utils.hpp>                // _nodiscard, utils::arguments::ArgParser
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Manager
    #include "xscene/ui/cli/request.hpp"      // xscene::ui::cli::Request
    #include <filesystem>                     // std::filesystem::path

namespace xscene { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class Xscene {
    private:
        utils::arguments::ArgParser _parser{"xscene"};
        xscene::ui::cli::Request _request;
        int _exit = OK;

        // ---------- Pre-Function -------- //
        void doctor_(const xscene::manage::Manager& manager);
        void window_(xscene::manage::Manager& manager, const std::filesystem::path& lock); // --gui
        void watch_(xscene::manage::Manager& manager, const std::filesystem::path& lock); // until stopped
        void auto_(const xscene::manage::Manager& manager); // automatic snapshot on or off
        void login_(const xscene::manage::Manager& manager); // login rules on or off
        void countdown_(xscene::manage::Manager& manager); // --gui login
        void interface_(xscene::manage::Manager& manager); // no command given
        void record_(xscene::manage::Manager& manager); // what is typed in this terminal, as a macro
        void record_window_(xscene::manage::Manager& manager); // --global: what is typed in any window
        void dispatch_(xscene::manage::Manager& manager, const std::filesystem::path& runtime);
    public:
        // ---------- Pre-Function -------- //
        void init(const int argc, const char* const argv[]);
        void run(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int exit(void) const {return this->_exit;};
};

} // namespace end

#endif /* XSCENE_XSCENE_H */
