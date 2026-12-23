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
##  @file Loader.hpp

File Description:
##  Loads a scene: opens its terminals and applications and puts their windows in place
\**************************************************************/

#ifndef XSCENE_LOADER_H
    #define XSCENE_LOADER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include "xscene/core/system/IDesktop.hpp"  // xscene::system::IDesktop
    #include "xscene/core/terminal/Opener.hpp"  // xscene::terminal::Opener
    #include "xscene/core/apply/ApplyType.hpp"  // xscene::apply::LoadReport
    #include "xscene/core/app/AppCatalog.hpp"   // xscene::app::AppCatalog
    #include "xscene/core/app/matcher.hpp"      // xscene::app::WindowCriteria
    #include "xscene/core/scene/Scene.hpp"      // xscene::scene::Scene
    #include <filesystem>                       // std::filesystem::path
    #include <functional>                       // std::function
    #include <optional>                         // std::optional
    #include <utility>                          // std::move
    #include <cstdint>                          // std::uint64_t
    #include <string>                           // std::string
    #include <chrono>                           // std::chrono::milliseconds
    #include <vector>                           // std::vector
    #include <map>                              // std::map
    #include <set>                              // std::set

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Progress = std::function<void(const xscene::apply::ItemReport&)>;
// Runs a macro of the scene once what it waits for is there, with the window of that item when it has one
using MacroRunner = std::function<xscene::apply::ItemReport(const xscene::scene::Macro&, const std::optional<std::uint64_t>)>;

//----------------------------------------------------------------//
/* STRUCT */
struct LoaderOptions {
    std::filesystem::path home;
    std::chrono::milliseconds windowTimeout = std::chrono::seconds(15); // of a window to place or to wait for
};

struct LoaderContext {
    xscene::system::ILauncher& launcher;
    xscene::system::IDesktop& desktop;
    const xscene::app::AppCatalog& catalog;
    xscene::terminal::Opener& opener;
    xscene::apply::Sleep sleep;
};

// A window nothing waited for: looked for once everything is started, to be closed with the scene
struct PendingWindow {
    std::size_t opened = 0; // index in the report
    xscene::app::WindowCriteria criteria;
    std::set<std::uint64_t> before; // windows there before its start
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * Terminals first, then applications. A macro runs after the item named by its `after`,
 * the other ones at the end. A failed item does not stop the next ones
*/
class Loader {
    private:
        xscene::apply::LoaderContext _context;
        xscene::apply::LoaderOptions _options;
        xscene::apply::Progress _progress;
        xscene::apply::MacroRunner _macros;
        std::set<std::uint64_t> _taken; // windows given to an item
        std::map<std::string, std::uint64_t> _items; // <`after` of the macros, window of the item>
        std::vector<xscene::apply::PendingWindow> _pending;

        // ---------- Pre-Function -------- //
        void report_(xscene::apply::LoadReport& report, xscene::apply::ItemReport item);
        void terminal_(const xscene::scene::Scene& scene, const std::size_t index, const bool dryRun, xscene::apply::LoadReport& report);
        void app_(const xscene::scene::App& app, const bool needWindow, const bool dryRun, xscene::apply::LoadReport& report);
        void collect_(xscene::apply::LoadReport& report);
        void after_(const xscene::scene::Scene& scene, const std::string& after, const bool dryRun, xscene::apply::LoadReport& report);
        // New window matching the criteria; an existing one when nothing new shows up
        _nodiscard std::optional<xscene::system::Window> wait_(const xscene::app::WindowCriteria& criteria, const std::set<std::uint64_t>& before);
        // Empty when the window is where the scene wants it
        _nodiscard std::string place_(const std::uint64_t window, const xscene::scene::Placement& place);
        _nodiscard std::set<std::uint64_t> windows_(void);
    public:
        // ---------- Pre-Function -------- //
        // Nothing is started nor moved with dryRun
        _nodiscard xscene::apply::LoadReport load(const xscene::scene::Scene& scene, const bool dryRun);

        // ------------ Function ---------- //
        /* setter */
        inline void onProgress(xscene::apply::Progress progress) {this->_progress = std::move(progress);};
        inline void onMacro(xscene::apply::MacroRunner macros)   {this->_macros = std::move(macros);};

        // ---------- Constructor --------- //
        Loader(xscene::apply::LoaderContext context, xscene::apply::LoaderOptions options);
};

} // namespace end

#endif /* XSCENE_LOADER_H */
