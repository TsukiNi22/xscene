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
##  @file SceneStore.hpp

File Description:
##  Scene files of the user, one TOML file per scene
\**************************************************************/

#ifndef XSCENE_SCENESTORE_H
    #define XSCENE_SCENESTORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "xscene/core/scene/Scene.hpp"  // xscene::scene::Scene
    #include <filesystem>                   // std::filesystem::path
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Parsed content of a scene file anywhere (import). Throws Read, Parser
_nodiscard xscene::scene::Scene load_file(const std::filesystem::path& file);

//----------------------------------------------------------------//
/* CLASS */
class SceneStore {
    private:
        std::filesystem::path _folder;
    public:
        // ---------- Pre-Function -------- //
        /* reading: a name is a file name without extension, InvalidArgument otherwise */
        _nodiscard std::vector<std::string> names(void) const; // sorted
        _nodiscard std::filesystem::path file(const std::string& name) const;
        _nodiscard bool contains(const std::string& name) const;
        _nodiscard std::string content(const std::string& name) const; // raw file, Read when missing
        _nodiscard xscene::scene::Scene load(const std::string& name) const;
        /* writing: comments and unknown keys of an existing file are kept */
        void save(const std::string& name, const xscene::scene::Scene& scene) const;
        void write(const std::string& name, const std::string& content) const; // raw content, atomic
        bool remove(const std::string& name) const; // false: no such scene

        // ---------- Constructor --------- //
        explicit SceneStore(std::filesystem::path folder): _folder{std::move(folder)} { /* Nothing */ };
};

} // namespace end

#endif /* XSCENE_SCENESTORE_H */
