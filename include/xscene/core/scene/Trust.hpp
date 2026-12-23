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
##  @file Trust.hpp

File Description:
##  Approval of the scene files before their commands run
\**************************************************************/

#ifndef XSCENE_TRUST_H
    #define XSCENE_TRUST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include <x/app/paths/files.hpp> // x::app::read_file
    #include <filesystem>            // std::filesystem::path
    #include <optional>              // std::optional
    #include <string>                // std::string

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * A scene runs commands: its content is shown and approved before its first load, and again once it changed.
 * The approved copy is kept, so that the next approval can show what changed
*/
class Trust {
    private:
        std::filesystem::path _folder; // approved copies
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::filesystem::path file(const std::string& name) const; // of the approved copy
        _nodiscard std::filesystem::path file(const std::string& name) const; // of the approved copy
        _nodiscard bool approved(const std::string& name, const std::string& content) const;
        void approve(const std::string& name, const std::string& content) const;
        void forget(const std::string& name) const;

        // ------------ Function ---------- //
        _nodiscard inline std::optional<std::string> previous(const std::string& name) const {return x::app::read_file(this->file(name));}; // last approved content

        // ---------- Constructor --------- //
        explicit Trust(std::filesystem::path folder): _folder{std::move(folder)} { /* Nothing */ };
};

} // namespace end

#endif /* XSCENE_TRUST_H */
