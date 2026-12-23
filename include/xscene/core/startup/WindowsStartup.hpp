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
##  @file WindowsStartup.hpp

File Description:
##  Start-up entries of Windows: the Run keys and the Startup folders
\**************************************************************/

#ifndef XSCENE_WINDOWSSTARTUP_H
    #define XSCENE_WINDOWSSTARTUP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/startup/IStartup.hpp"  // xscene::startup::IStartup, Entry, Change
    #include "xscene/core/system/ILauncher.hpp"  // xscene::system::ILauncher, RunResult
    #include <x/app/environment.hpp>             // x::app::Environment
    #include <filesystem>                        // std::filesystem::path
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    #include <map>                               // std::map

namespace xscene::startup { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct WindowsFolders {
    std::filesystem::path user; // Startup folder of the user
    std::filesystem::path common; // Startup folder of every user
    std::filesystem::path journal; // file: what was disabled, and the state before
};

// An entry and where Windows keeps its state
struct WindowsEntry {
    xscene::startup::Entry entry;
    std::string approved; // subkey of StartupApproved: Run, Run32, StartupFolder
};

// A line of the journal
struct Disabled {
    std::string approved;
    std::string previous; // hexadecimal state before, "-" = there was none
    std::string id;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// APPDATA and ProgramData, state: folder of xscene
_nodiscard xscene::startup::WindowsFolders windows_folders(const x::app::Environment& environment, const std::filesystem::path& state);

//----------------------------------------------------------------//
/* CLASS */
// The registry is reached through reg.exe: an entry is disabled like the Task Manager does it,
// by its value of StartupApproved, for the current user only
class WindowsStartup final: public xscene::startup::IStartup {
    private:
        xscene::system::ILauncher& _launcher;
        xscene::startup::WindowsFolders _folders;

        // ---------- Pre-Function -------- //
        _nodiscard std::map<std::string, std::string> values_(const std::string& key) const; // <name, data>
        _nodiscard std::vector<xscene::startup::WindowsEntry> entries_(void) const;
        _nodiscard std::vector<xscene::startup::Disabled> journal_(void) const;
        void keep_(const std::vector<xscene::startup::Disabled>& lines) const; // as the journal
        void forget_(const std::string& id) const; // of the journal
        void set_(const std::string& approved, const std::string& id, const std::string& data) const; // "-": removed
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xscene::startup::Entry> list(void) const override;
        bool disable(const std::string& id) override;
        void enable(const std::string& id) override;
        _nodiscard std::vector<xscene::startup::Change> restore(void) override;

        // ---------- Constructor --------- //
        WindowsStartup(xscene::system::ILauncher& launcher, xscene::startup::WindowsFolders folders);
};

} // namespace end

#endif /* XSCENE_WINDOWSSTARTUP_H */
