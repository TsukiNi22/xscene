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
##  @file request.hpp

File Description:
##  Command line: what is asked
\**************************************************************/

#ifndef XSCENE_REQUEST_H
    #define XSCENE_REQUEST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Arguments
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard, utils::arguments::ArgParser
    #include <x/app/cli/completion.hpp> // x::app::Completion
    #include <x/app/cli/common.hpp>     // x::app::Common
    #include <string>                   // std::string
    #include <vector>                   // std::vector

namespace xscene::ui::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Request {
    x::app::Common common; // flags every application of xsuite has
    std::string command; // "" = the interface
    std::vector<std::string> targets;
    std::string name; // --name of import and record
    std::string after; // --after of record: terminal:<n> or app:<id>
    bool global = false; // --global of record
    bool dryRun = false;
    bool yes = false; // --yes: not asked, never a forced close
    bool background = false; // --background of --gui: only the tray
};

//----------------------------------------------------------------//
/* PROTOTYPE */
void setup_parser(utils::arguments::ArgParser& parser);

// Throws InvalidArgument on an unknown command or a wrong number of targets; -h prints the help and throws None
_nodiscard xscene::ui::cli::Request parse_request(const utils::arguments::ArgParser& parser, const int argc, const char* const argv[]);

_nodiscard x::app::Completion completion(void);

} // namespace end

#endif /* XSCENE_REQUEST_H */
