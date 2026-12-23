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
##  @file SystemType.hpp

File Description:
##  What the core asks of the system: programs, windows and processes
\**************************************************************/

#ifndef XSCENE_SYSTEMTYPE_H
    #define XSCENE_SYSTEMTYPE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include <x/desktop/geometry.hpp> // x::desktop::Rect
    #include <cstdint>                // std::uint64_t
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <map>                    // std::map

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// A program to start: argv[0] is the program (a name looked up in PATH or a path)
struct Launch {
    std::vector<std::string> argv;
    std::string folder; // "" = the one of the application
    std::map<std::string, std::string> environment; // added to the current one
    bool operator==(const Launch&) const = default;
};

struct RunResult {
    int code = -1; // -1: could not run
    std::string output;
    _nodiscard inline bool ok(void) const {return this->code == 0;};
};

struct Window {
    std::uint64_t id = 0;
    std::string app; // application id, window class or program name
    std::string title;
    long long pid = 0; // 0 = unknown
    x::desktop::Rect frame;
    int workspace = 0; // 1 based, 0 = unknown or on every workspace
    bool focused = false;
};

struct Process {
    long long pid = 0;
    long long parent = 0;
    std::string name; // program name
    std::vector<std::string> command; // argv
    std::string cwd; // "" = not readable
};

} // namespace end

#endif /* XSCENE_SYSTEMTYPE_H */
