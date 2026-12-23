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
##  @file SceneStore.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/SceneParser.hpp"
#include "xscene/core/scene/SceneStore.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/service/Service.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

_nodiscard xscene::scene::Scene xscene::scene::load_file(const std::filesystem::path& file)
{
    x::app::Document document(file, x::app::Format::Toml);

    if (!document.load()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such file: " + file.string());
    xscene::scene::Scene scene = xscene::scene::parse_scene(document.values());
    if (scene.name.empty()) scene.name = file.stem().string();
    return scene;
}

_nodiscard std::vector<std::string> xscene::scene::SceneStore::names(void) const
{
    std::vector<std::string> names;
    std::error_code error;

    // A missing folder is an empty store, not an error
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_folder, error)) {
        const std::filesystem::path& path = entry.path();
        if (path.extension() == ".toml" && !path.stem().string().starts_with('.')) names.push_back(path.stem().string());
    }
    std::ranges::sort(names);
    return names;
}

_nodiscard std::filesystem::path xscene::scene::SceneStore::file(const std::string& name) const
{
    x::app::check_name(name);
    return this->_folder / (name + ".toml");
}

_nodiscard bool xscene::scene::SceneStore::contains(const std::string& name) const
{
    std::error_code error;
    return std::filesystem::is_regular_file(this->file(name), error);
}

_nodiscard std::string xscene::scene::SceneStore::content(const std::string& name) const
{
    const std::optional<std::string> content = x::app::read_file(this->file(name));

    if (!content.has_value()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such scene: " + name);
    return *content;
}

_nodiscard xscene::scene::Scene xscene::scene::SceneStore::load(const std::string& name) const
{
    if (!this->contains(name)) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such scene: " + name);
    xscene::scene::Scene scene = xscene::scene::load_file(this->file(name));
    scene.name = name; // the file name is the name typed by the user
    return scene;
}

void xscene::scene::SceneStore::save(const std::string& name, const xscene::scene::Scene& scene) const
{
    x::app::make_private_folder(this->_folder);
    x::app::Document document(this->file(name), x::app::Format::Toml);
    (void)document.load(); // an invalid file throws: it is never overwritten
    xscene::scene::write_scene(scene, document.values());
    document.values()["name"] = name;
    document.save();
}

void xscene::scene::SceneStore::write(const std::string& name, const std::string& content) const
{
    x::app::make_private_folder(this->_folder);
    x::app::write_file(this->file(name), content);
}

bool xscene::scene::SceneStore::remove(const std::string& name) const
{
    std::error_code error;
    const bool removed = std::filesystem::remove(this->file(name), error);

    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "cannot remove the scene '" + name + "': " + error.message());
    return removed;
}
