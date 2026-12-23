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
##  @file Cli.hpp

File Description:
##  Commands of the command line
\**************************************************************/

#ifndef XSCENE_CLI_H
    #define XSCENE_CLI_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "xscene/core/manage/Manager.hpp" // xscene::manage::Manager, Review
    #include "xscene/ui/cli/request.hpp"      // xscene::ui::cli::Request
    #include <ostream>                        // std::ostream
    #include <istream>                        // std::istream
    #include <string>                         // std::string
    #include <vector>                         // std::vector

namespace xscene::ui::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Streams {
    std::istream& in;
    std::ostream& out;
    std::ostream& errors;
    bool interactive = false; // a person answers on `in`
};

//----------------------------------------------------------------//
/* CLASS */
class Cli {
    private:
        xscene::manage::Manager& _manager;
        xscene::ui::cli::Streams _streams;

        // ---------- Pre-Function -------- //
        _nodiscard bool confirm_(const std::string& question); // false when nobody can answer
        // Show the scene and ask: true once approved
        _nodiscard bool approve_(const xscene::manage::Review& review);
        // Ask (unless agreed), ask them to close, offer to force. False: some are left open
        _nodiscard bool closing_(const std::vector<xscene::apply::Target>& targets, const std::string& question, const bool agreed);
        void list_targets_(const std::vector<xscene::apply::Target>& targets);
        // Before a load: the other applications, for a scene which asks for it
        void close_others_(const xscene::ui::cli::Request& request);
        _nodiscard xscene::apply::Progress progress_(const xscene::ui::cli::Request& request);
        _nodiscard int report_(const xscene::ui::cli::Request& request, const xscene::apply::LoadReport& report);
        /* commands */
        int list_(const xscene::ui::cli::Request& request);
        int show_(const xscene::ui::cli::Request& request);
        int load_(const xscene::ui::cli::Request& request);
        int remove_(const xscene::ui::cli::Request& request);
        int import_(const xscene::ui::cli::Request& request);
        int trust_(const xscene::ui::cli::Request& request);
        int snapshot_(const xscene::ui::cli::Request& request);
        int close_(const xscene::ui::cli::Request& request);
        int restore_(const xscene::ui::cli::Request& request);
        int startup_(const xscene::ui::cli::Request& request);
        int startup_list_(const xscene::ui::cli::Request& request);
        int login_(const xscene::ui::cli::Request& request);
    public:
        // ---------- Pre-Function -------- //
        // Return: the exit code. The command of the request is one of parse_request, not empty
        int run(const xscene::ui::cli::Request& request);

        // The steps of a recording, shown and saved in the scene once agreed. Return: the exit code
        int keep(const std::string& scene, const xscene::scene::Macro& macro);

        // ---------- Constructor --------- //
        Cli(xscene::manage::Manager& manager, const xscene::ui::cli::Streams streams): _manager{manager}, _streams{streams} { /* Nothing */ };
};

} // namespace end

#endif /* XSCENE_CLI_H */
