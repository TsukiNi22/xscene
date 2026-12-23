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
##  @file Record.hpp

File Description:
##  What the loads of a scene opened, to close it later
\**************************************************************/

#ifndef XSCENE_RECORD_H
    #define XSCENE_RECORD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "xscene/core/system/SystemType.hpp"  // xscene::system::Window, Process
    #include "xscene/core/apply/ApplyType.hpp"    // xscene::apply::LoadReport
    #include "xscene/core/apply/Closer.hpp"       // xscene::apply::Target
    #include <filesystem>                         // std::filesystem::path
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Record {
    std::string boot; // the identifiers mean nothing after another start of the computer
    std::vector<xscene::apply::Target> targets;
    std::vector<std::string> sessions; // tmux, never closed: only told
    bool operator==(const Record&) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The windows of what was opened, the programs still alive of what has no window
void record_opened(xscene::apply::Record& record, const xscene::apply::LoadReport& report, const std::vector<xscene::system::Window>& windows, const std::vector<xscene::system::Process>& processes);

//----------------------------------------------------------------//
/* CLASS */
class RecordStore {
    private:
        std::filesystem::path _folder;

        // ---------- Pre-Function -------- //
        _nodiscard std::filesystem::path file_(const std::string& name) const;
    public:
        // ---------- Pre-Function -------- //
        // Empty when the scene was not loaded. Throws Parser on a broken file
        _nodiscard xscene::apply::Record load(const std::string& name) const;
        void save(const std::string& name, const xscene::apply::Record& record) const;
        void remove(const std::string& name) const;

        // ---------- Constructor --------- //
        explicit RecordStore(std::filesystem::path folder): _folder{std::move(folder)} { /* Nothing */ };
};

} // namespace end

#endif /* XSCENE_RECORD_H */
