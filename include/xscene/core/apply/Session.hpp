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
##  @file Session.hpp

File Description:
##  Automatic snapshot, kept apart from the scenes and offered after a restart
\**************************************************************/

#ifndef XSCENE_SESSION_H
    #define XSCENE_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/scene/SceneStore.hpp"  // xscene::scene::SceneStore
    #include "xscene/core/scene/Scene.hpp"       // xscene::scene::Scene
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional
    #include <string>                            // std::string

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * Two files of a private folder, written by xscene only: the snapshot of this start of the computer,
 * and the one of the start before, set aside before anything replaces it
*/
class Session {
    private:
        std::filesystem::path _folder;
        xscene::scene::SceneStore _store;

        // ---------- Pre-Function -------- //
        void rotate_(const std::string& boot) const;
    public:
        // ---------- Pre-Function -------- //
        // False when there is nothing to keep: the snapshot of before stays
        bool save(const xscene::scene::Scene& scene, const std::string& boot) const;
        // What was open before the last restart, nullopt: nothing to offer
        _nodiscard std::optional<xscene::scene::Scene> previous(const std::string& boot) const;
        void dismiss(void) const; // no more offered, still there for "restore"
        _nodiscard bool dismissed(void) const;
        void forget(void) const; // the previous one was restored

        // ---------- Constructor --------- //
        explicit Session(const std::filesystem::path& folder): _folder{folder}, _store{folder} { /* Nothing */ };
};

} // namespace end

#endif /* XSCENE_SESSION_H */
