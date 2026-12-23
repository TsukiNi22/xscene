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
##  @file XdgStartup.hpp

File Description:
##  Start-up entries of the freedesktop autostart folders
\**************************************************************/

#ifndef XSCENE_XDGSTARTUP_H
    #define XSCENE_XDGSTARTUP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/startup/IStartup.hpp"  // xscene::startup::IStartup, Entry, Change
    #include <x/app/environment.hpp>             // x::app::Environment
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xscene::startup { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct XdgFolders {
    std::filesystem::path user; // where the overrides are written
    std::vector<std::filesystem::path> system; // the most important first
    std::filesystem::path journal; // what was disabled, and the files as they were
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// XDG_CONFIG_HOME and XDG_CONFIG_DIRS, state: folder of xscene
_nodiscard xscene::startup::XdgFolders xdg_folders(const x::app::Environment& environment, const std::filesystem::path& home, const std::filesystem::path& state);

//----------------------------------------------------------------//
/* CLASS */
class XdgStartup final: public xscene::startup::IStartup {
    private:
        xscene::startup::XdgFolders _folders;

        // ------------ Function ---------- //
        _nodiscard inline std::filesystem::path journal_(const std::string& id, const char* kind) const {return this->_folders.journal / (id + kind);};

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<xscene::startup::Entry> entry_(const std::string& id) const;
        void forget_(const std::string& id) const; // of the journal
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xscene::startup::Entry> list(void) const override;
        bool disable(const std::string& id) override;
        void enable(const std::string& id) override;
        _nodiscard std::vector<xscene::startup::Change> restore(void) override;

        // ---------- Constructor --------- //
        explicit XdgStartup(xscene::startup::XdgFolders folders);
};

} // namespace end

#endif /* XSCENE_XDGSTARTUP_H */
