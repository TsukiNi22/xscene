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
##  @file Scene.hpp

File Description:
##  Model of a scene: terminals, apps and macros
\**************************************************************/

#ifndef XSCENE_SCENE_H
    #define XSCENE_SCENE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include <x/desktop/geometry.hpp> // x::desktop::Rect
    #include <optional>               // std::optional
    #include <string>                 // std::string
    #include <vector>                 // std::vector

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class SplitDirection {
    Right,
    Down,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Pane {
    std::string cwd; // "" = folder of the parent
    std::vector<std::string> run; // typed in this order in the shell of the pane
    bool operator==(const Pane&) const = default;
};

struct SplitPane {
    xscene::scene::SplitDirection direction = xscene::scene::SplitDirection::Right;
    xscene::scene::Pane pane;
    bool operator==(const SplitPane&) const = default;
};

struct Tab {
    std::string title;
    xscene::scene::Pane pane;
    std::vector<xscene::scene::SplitPane> splits;
    bool operator==(const Tab&) const = default;
};

struct Placement {
    std::optional<int> workspace; // 1 based
    std::optional<x::desktop::Rect> frame; // desktop pixels
    _nodiscard inline bool empty(void) const {return !this->workspace.has_value() && !this->frame.has_value();};
    bool operator==(const Placement&) const = default;
};

struct Terminal {
    std::string app; // driver ("kitty", "konsole"...), "" = the default one
    std::string tmux; // session name, "" = no tmux unless the layout needs it
    xscene::scene::Tab main; // first tab: title, folder, commands, splits
    std::vector<xscene::scene::Tab> tabs; // the tabs after the first one
    xscene::scene::Placement place;
    _nodiscard inline bool hasLayout(void) const {return !this->tabs.empty() || !this->main.splits.empty();};
    bool operator==(const Terminal&) const = default;
};

struct App {
    std::string id; // desktop entry id ("org.mozilla.firefox") or program
    std::vector<std::string> urls;
    std::vector<std::string> files;
    std::vector<std::string> args; // added after the files and URLs
    std::string cwd;
    xscene::scene::Placement place;
    bool operator==(const App&) const = default;
};

struct Macro {
    std::string name;
    std::string after; // "app:<id>" or "terminal:<index>", "" = after everything
    std::vector<std::string> keys; // "ctrl+l", "text:...", "enter", "wait:500ms"...
    bool operator==(const Macro&) const = default;
};

struct Scene {
    std::string name;
    std::string description;
    bool closeOthers = false; // close every other window (asked first)
    std::vector<std::string> keep; // apps left open by closeOthers
    std::vector<xscene::scene::Terminal> terminals;
    std::vector<xscene::scene::App> apps;
    std::vector<xscene::scene::Macro> macros;
    bool operator==(const Scene&) const = default;
};

} // namespace end

#endif /* XSCENE_SCENE_H */
