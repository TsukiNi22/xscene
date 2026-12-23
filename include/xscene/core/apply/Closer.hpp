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
##  @file Closer.hpp

File Description:
##  Closing windows: asked first, forced only after an answer of the user
\**************************************************************/

#ifndef XSCENE_CLOSER_H
    #define XSCENE_CLOSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "xscene/core/system/IProcesses.hpp"  // xscene::system::IProcesses
    #include "xscene/core/system/IDesktop.hpp"    // xscene::system::IDesktop
    #include "xscene/core/apply/ApplyType.hpp"    // xscene::apply::Sleep
    #include "xscene/core/apply/Protected.hpp"    // xscene::apply::Protected
    #include <functional>                         // std::function
    #include <cstdint>                            // std::uint64_t
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <chrono>                             // std::chrono::milliseconds

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// What can be closed
struct Target {
    std::uint64_t window = 0; // 0 = a program without a window
    long long pid = 0; // 0 = unknown
    std::string app; // application of the window, or name of the program
    std::string title;
    bool operator==(const Target&) const = default;
};

struct CloserContext {
    xscene::system::IDesktop& desktop;
    xscene::system::IProcesses& processes;
    xscene::apply::Sleep sleep;
};

struct CloserOptions {
    std::vector<std::string> protect; // of the settings
    std::vector<long long> hosts; // processes the application runs in
    std::chrono::milliseconds timeout = std::chrono::seconds(10); // given to close
};

//----------------------------------------------------------------//
/* TYPEDEF */
using ClosingProgress = std::function<void(const std::size_t)>; // number of targets still open

//----------------------------------------------------------------//
/* PROTOTYPE */
// "app - title", as listed before and during a closing
_nodiscard std::string describe_target(const xscene::apply::Target& target);

//----------------------------------------------------------------//
/* CLASS */
/*
 * The protected windows and processes are left out of every operation, even when asked for:
 * the processes are read again each time, a list made before cannot close what became protected
*/
class Closer {
    private:
        xscene::apply::CloserContext _context;
        xscene::apply::CloserOptions _options;

        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xscene::apply::Target> allowed_(const std::vector<xscene::apply::Target>& targets) const;
    public:
        // ---------- Pre-Function -------- //
        // Every window but the protected ones and the ones of the applications to keep
        _nodiscard std::vector<xscene::apply::Target> others(const std::vector<std::string>& keep) const;
        // The windows of these applications, and their programs which show no window, the protected ones left out
        _nodiscard std::vector<xscene::apply::Target> named(const std::vector<std::string>& names) const;
        // Ask them to close, an application may keep its window (unsaved work)
        void ask(const std::vector<xscene::apply::Target>& targets);
        // ask() then wait for the timeout. Return: the ones still open
        _nodiscard std::vector<xscene::apply::Target> close(const std::vector<xscene::apply::Target>& targets, const xscene::apply::ClosingProgress& progress = {});
        /*
         * Kill their processes: ONLY after an explicit answer of the user. A process which also has
         * a window out of the targets is left alone. Return: the ones still open
        */
        _nodiscard std::vector<xscene::apply::Target> force(const std::vector<xscene::apply::Target>& targets);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::chrono::milliseconds timeout(void) const {return this->_options.timeout;};
        // The targets which are still open and not protected
        _nodiscard inline std::vector<xscene::apply::Target> remaining(const std::vector<xscene::apply::Target>& targets) const {return this->allowed_(targets);};

        // ---------- Constructor --------- //
        Closer(xscene::apply::CloserContext context, xscene::apply::CloserOptions options);
};

} // namespace end

#endif /* XSCENE_CLOSER_H */
