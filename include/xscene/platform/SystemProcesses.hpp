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
##  @file SystemProcesses.hpp

File Description:
##  Processes of the user on this computer
\**************************************************************/

#ifndef XSCENE_SYSTEMPROCESSES_H
    #define XSCENE_SYSTEMPROCESSES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/IProcesses.hpp" // xscene::system::IProcesses
    #include <x/app/system.hpp>                  // x::app::process_id
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class SystemProcesses final: public xscene::system::IProcesses {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xscene::system::Process> list(void) const override;
        _nodiscard bool alive(const long long pid) const override;
        _nodiscard std::string boot(void) const override;
        bool terminate(const long long pid) override; // Linux: SIGTERM, Windows: its windows are asked to close
        bool kill(const long long pid) override;

        // ------------ Function ---------- //
        long long self(void) const override {return x::app::process_id();};
};

} // namespace end

#endif /* XSCENE_SYSTEMPROCESSES_H */
