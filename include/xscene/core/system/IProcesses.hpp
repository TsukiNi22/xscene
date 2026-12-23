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
##  @file IProcesses.hpp

File Description:
##  Interface of the processes of the user
\**************************************************************/

#ifndef XSCENE_IPROCESSES_H
    #define XSCENE_IPROCESSES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/SystemType.hpp" // xscene::system::Process
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class IProcesses {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<xscene::system::Process> list(void) const = 0; // of the current user
        _nodiscard virtual long long self(void) const = 0; // pid of the application
        _nodiscard virtual std::string boot(void) const = 0; // changes at each start of the computer, "" = unknown
        _nodiscard virtual bool alive(const long long pid) const = 0;
        virtual bool terminate(const long long pid) = 0; // asks to quit
        virtual bool kill(const long long pid) = 0; // forced: only after an explicit answer of the user

        // ----------- Destructor --------- //
        virtual ~IProcesses() = default;
};

} // namespace end

#endif /* XSCENE_IPROCESSES_H */
