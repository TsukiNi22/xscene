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
##  @file Protected.hpp

File Description:
##  What is never closed: the desktop shell, xscene, xcluster and the protected list
\**************************************************************/

#ifndef XSCENE_PROTECTED_H
    #define XSCENE_PROTECTED_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/SystemType.hpp" // xscene::system::Window, Process
    #include <string_view>                       // std::string_view
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    #include <set>                               // std::set

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool is_desktop_shell(std::string_view app); // panel, desktop, compositor

//----------------------------------------------------------------//
/* CLASS */

/*
 * Built from the processes of now. A process is protected when it is xscene, hosts xscene or a
 * process of xcluster (its parents), or is named like an entry of the protected list
*/
class Protected {
    private:
        std::vector<std::string> _names; // of the protected list, lower case
        std::set<long long> _pids;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool window(const xscene::system::Window& window) const;
        _nodiscard bool process(const xscene::system::Process& process) const;

        // ---------- Constructor --------- //
        Protected(const std::vector<xscene::system::Process>& processes, const long long self, const std::vector<std::string>& names, const std::vector<long long>& hosts = {}); // hosts: what the application runs in
};

} // namespace end

#endif /* XSCENE_PROTECTED_H */
