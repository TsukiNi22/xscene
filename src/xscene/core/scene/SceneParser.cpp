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
##  @file SceneParser.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/SceneParser.hpp"
#include "xscene/core/system/errors.hpp"
#include "xscene/core/macro/Step.hpp"
#include <cstddef>
#include <string>
#include <vector>

// Always throws: the key path and what was expected
[[noreturn]] static void reject(const std::string& path, const std::string& expected)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, path + ": " + expected);
}

_nodiscard static std::string read_string(const x::app::Value& table, const std::string& path, const char* key)
{
    const x::app::Value::const_iterator it = table.find(key);

    if (it == table.end()) return "";
    if (!it->is_string()) reject(path + key, "expected a string");
    return it->get<std::string>();
}

_nodiscard static std::vector<std::string> read_list(const x::app::Value& table, const std::string& path, const char* key)
{
    const x::app::Value::const_iterator it = table.find(key);
    std::vector<std::string> values;

    if (it == table.end()) return values;
    if (!it->is_array()) reject(path + key, "expected a list of strings");
    for (const x::app::Value& value: *it) {
        if (!value.is_string()) reject(path + key, "expected a list of strings");
        values.push_back(value.get<std::string>());
    }
    return values;
}

// The tables of an array of tables, empty when the key is absent
_nodiscard static std::vector<const x::app::Value*> read_tables(const x::app::Value& table, const std::string& path, const char* key)
{
    const x::app::Value::const_iterator it = table.find(key);
    std::vector<const x::app::Value*> tables;

    if (it == table.end()) return tables;
    if (!it->is_array()) reject(path + key, "expected an array of tables ([[" + std::string(key) + "]])");
    for (const x::app::Value& value: *it) {
        if (!value.is_object()) reject(path + key, "expected an array of tables ([[" + std::string(key) + "]])");
        tables.push_back(&value);
    }
    return tables;
}

_nodiscard static xscene::scene::Placement read_placement(const x::app::Value& table, const std::string& path)
{
    xscene::scene::Placement place;

    const x::app::Value::const_iterator workspace = table.find("workspace");
    if (workspace != table.end()) {
        if (!workspace->is_number_integer() || workspace->get<int>() < 1) reject(path + "workspace", "expected a workspace number (1 or more)");
        place.workspace = workspace->get<int>();
    }
    const x::app::Value::const_iterator frame = table.find("geometry");
    if (frame != table.end()) {
        bool valid = frame->is_array() && frame->size() == 4;
        for (std::size_t i = 0; valid && i < 4; ++i)
            valid = (*frame)[i].is_number_integer();
        if (!valid || (*frame)[2].get<int>() <= 0 || (*frame)[3].get<int>() <= 0) reject(path + "geometry", "expected [x, y, width, height]");
        place.frame = x::desktop::Rect{(*frame)[0].get<int>(), (*frame)[1].get<int>(), (*frame)[2].get<int>(), (*frame)[3].get<int>()};
    }
    return place;
}

_nodiscard static xscene::scene::Pane read_pane(const x::app::Value& table, const std::string& path)
{
    return xscene::scene::Pane{read_string(table, path, "cwd"), read_list(table, path, "run")};
}

_nodiscard static xscene::scene::Tab read_tab(const x::app::Value& table, const std::string& path)
{
    xscene::scene::Tab tab;
    std::size_t index = 0;

    tab.title = read_string(table, path, "title");
    tab.pane = read_pane(table, path);
    for (const x::app::Value* split: read_tables(table, path, "split")) {
        const std::string sub = path + "split[" + std::to_string(index++) + "].";
        const std::string direction = read_string(*split, sub, "direction");
        if (!direction.empty() && direction != "right" && direction != "down") reject(sub + "direction", "expected \"right\" or \"down\"");
        tab.splits.push_back({direction == "down" ? xscene::scene::SplitDirection::Down : xscene::scene::SplitDirection::Right, read_pane(*split, sub)});
    }
    return tab;
}

_nodiscard static xscene::scene::Terminal read_terminal(const x::app::Value& table, const std::string& path)
{
    xscene::scene::Terminal terminal;
    std::size_t index = 0;

    terminal.app = read_string(table, path, "app");
    terminal.tmux = read_string(table, path, "tmux");
    if (terminal.tmux.find_first_of(".:") != std::string::npos) reject(path + "tmux", "a tmux session name cannot contain '.' or ':'");
    terminal.main = read_tab(table, path);
    for (const x::app::Value* tab: read_tables(table, path, "tab"))
        terminal.tabs.push_back(read_tab(*tab, path + "tab[" + std::to_string(index++) + "]."));
    terminal.place = read_placement(table, path);
    return terminal;
}

_nodiscard static xscene::scene::App read_app(const x::app::Value& table, const std::string& path)
{
    xscene::scene::App app;

    app.id = read_string(table, path, "id");
    if (app.id.empty()) reject(path + "id", "an app needs an id");
    app.urls = read_list(table, path, "urls");
    app.files = read_list(table, path, "files");
    app.args = read_list(table, path, "args");
    app.cwd = read_string(table, path, "cwd");
    app.place = read_placement(table, path);
    return app;
}

_nodiscard xscene::scene::Scene xscene::scene::parse_scene(const x::app::Value& root)
{
    xscene::scene::Scene scene;
    std::size_t index = 0;

    if (!root.is_object()) reject("scene", "expected a table");
    scene.name = read_string(root, "", "name");
    scene.description = read_string(root, "", "description");
    const x::app::Value::const_iterator close = root.find("close_others");
    if (close != root.end()) {
        if (!close->is_boolean()) reject("close_others", "expected true or false");
        scene.closeOthers = close->get<bool>();
    }
    scene.keep = read_list(root, "", "keep");

    for (const x::app::Value* table: read_tables(root, "", "terminal"))
        scene.terminals.push_back(read_terminal(*table, "terminal[" + std::to_string(index++) + "]."));
    index = 0;
    for (const x::app::Value* table: read_tables(root, "", "app"))
        scene.apps.push_back(read_app(*table, "app[" + std::to_string(index++) + "]."));
    index = 0;
    for (const x::app::Value* table: read_tables(root, "", "macro")) {
        const std::string path = "macro[" + std::to_string(index++) + "].";
        xscene::scene::Macro macro{read_string(*table, path, "name"), read_string(*table, path, "after"), read_list(*table, path, "keys")};
        if (macro.keys.empty()) reject(path + "keys", "a macro needs keys");
        // Refused at the load of the file: nothing is half typed for a mistake further on
        try {
            for (const std::string& step: macro.keys)
                (void)xscene::macro::parse_step(step);
        } catch (const utils::exception::IException& e) {
            reject(path + "keys", xscene::system::error_text(e));
        }
        scene.macros.push_back(macro);
    }
    return scene;
}

// Only what is set is written: an empty value removes the key
static void put(x::app::Value& table, const char* key, const std::string& value)
{
    if (value.empty()) table.erase(key);
    else table[key] = value;
}

static void put(x::app::Value& table, const char* key, const std::vector<std::string>& values)
{
    if (values.empty()) table.erase(key);
    else table[key] = values;
}

static void put_placement(x::app::Value& table, const xscene::scene::Placement& place)
{
    if (place.workspace.has_value()) table["workspace"] = *place.workspace;
    if (place.frame.has_value()) table["geometry"] = {place.frame->x, place.frame->y, place.frame->width, place.frame->height};
}

static void put_pane(x::app::Value& table, const xscene::scene::Pane& pane)
{
    put(table, "cwd", pane.cwd);
    put(table, "run", pane.run);
}

static void put_tab(x::app::Value& table, const xscene::scene::Tab& tab)
{
    put(table, "title", tab.title);
    put_pane(table, tab.pane);
    for (const xscene::scene::SplitPane& split: tab.splits) {
        x::app::Value value = x::app::Value::object();
        value["direction"] = xscene::scene::split_name(split.direction);
        put_pane(value, split.pane);
        table["split"].push_back(value);
    }
}

void xscene::scene::write_scene(const xscene::scene::Scene& scene, x::app::Value& root)
{
    x::app::Value terminals = x::app::Value::array();
    x::app::Value apps = x::app::Value::array();
    x::app::Value macros = x::app::Value::array();

    put(root, "name", scene.name);
    put(root, "description", scene.description);
    root["close_others"] = scene.closeOthers;
    put(root, "keep", scene.keep);

    for (const xscene::scene::Terminal& terminal: scene.terminals) {
        x::app::Value table = x::app::Value::object();
        put(table, "app", terminal.app);
        put(table, "tmux", terminal.tmux);
        put_tab(table, terminal.main);
        for (const xscene::scene::Tab& tab: terminal.tabs) {
            x::app::Value value = x::app::Value::object();
            put_tab(value, tab);
            table["tab"].push_back(value);
        }
        put_placement(table, terminal.place);
        terminals.push_back(table);
    }
    for (const xscene::scene::App& app: scene.apps) {
        x::app::Value table = x::app::Value::object();
        table["id"] = app.id;
        put(table, "urls", app.urls);
        put(table, "files", app.files);
        put(table, "args", app.args);
        put(table, "cwd", app.cwd);
        put_placement(table, app.place);
        apps.push_back(table);
    }
    for (const xscene::scene::Macro& macro: scene.macros) {
        x::app::Value table = x::app::Value::object();
        put(table, "name", macro.name);
        put(table, "after", macro.after);
        table["keys"] = macro.keys;
        macros.push_back(table);
    }

    if (terminals.empty()) root.erase("terminal");
    else root["terminal"] = terminals;
    if (apps.empty()) root.erase("app");
    else root["app"] = apps;
    if (macros.empty()) root.erase("macro");
    else root["macro"] = macros;
}
