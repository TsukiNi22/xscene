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
##  @file ILauncher.hpp

File Description:
##  Interface of the programs started by the application
\**************************************************************/

#ifndef XSCENE_ILAUNCHER_H
    #define XSCENE_ILAUNCHER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/SystemType.hpp" // xscene::system::Launch, RunResult
    #include <string_view>                       // std::string_view
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class ILauncher {
    public:
        // ---------- Pre-Function -------- //
        // Full path of a program of PATH (or the path itself when it is executable)
        _nodiscard virtual std::optional<std::filesystem::path> find(std::string_view program) const = 0;
        // Started detached: keeps running after the application. Return: the pid. Throws Process
        virtual long long start(const xscene::system::Launch& launch) = 0;
        // Run and wait (short commands: tmux, secret-tool...), never throws
        virtual xscene::system::RunResult run(const xscene::system::Launch& launch) = 0;
        // Run on the terminal of the application (an editor) and wait, without limit. Return: the exit code, -1 not started
        virtual int attach(const xscene::system::Launch& launch) = 0;

        // ----------- Destructor --------- //
        virtual ~ILauncher() = default;
};

} // namespace end

#endif /* XSCENE_ILAUNCHER_H */
