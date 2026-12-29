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
##  @file describe.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/describe.hpp"
#include <string_view>
#include <optional>
#include <string>
#include <vector>

_nodiscard static std::string join(const std::vector<std::string>& items, const std::string_view separator)
{
    std::string joined;

    for (const std::string& item: items) {
        if (!joined.empty()) joined += separator;
        joined += xscene::scene::printable(item);
    }
    return joined;
}

// The words around what the scene names, which stays as written
struct Words {
    const char* closes;
    const char* nothing;
    const char* in;
    const char* run;
    const char* tab;
    const char* right;
    const char* down;
    const char* app;
    const char* workspace;
    const char* at;
    const char* after;
};

static constexpr Words ENGLISH = {
    "closes the other windows, asked first (kept: ", "nothing more", " in ", "      run: ", "    tab",
    "    split right", "    split down", "app ", " [workspace ", " [at ", " (after ",
};

static constexpr Words FRENCH = {
    "ferme les autres fenêtres, après confirmation (gardées : ", "rien de plus", " dans ", "      lance : ", "    onglet",
    "    volet à droite", "    volet en bas", "application ", " [espace de travail ", " [à ", " (après ",
};

_nodiscard static std::string placement(const Words& words, const xscene::scene::Placement& place)
{
    std::string text;

    if (place.workspace.has_value()) text += words.workspace + std::to_string(*place.workspace) + "]";
    if (place.frame.has_value())
        text += words.at + std::to_string(place.frame->x) + "," + std::to_string(place.frame->y) + " " + std::to_string(place.frame->width) + "x" + std::to_string(place.frame->height) + "]";
    return text;
}

static void pane(const Words& words, std::vector<std::string>& lines, const std::string& label, const xscene::scene::Pane& pane)
{
    lines.push_back(label + (pane.cwd.empty() ? "" : words.in + xscene::scene::printable(pane.cwd)));
    for (const std::string& command: pane.run)
        lines.push_back(words.run + xscene::scene::printable(command));
}

static void tab(const Words& words, std::vector<std::string>& lines, const std::string& label, const xscene::scene::Tab& tab)
{
    pane(words, lines, label + (tab.title.empty() ? "" : " \"" + xscene::scene::printable(tab.title) + "\""), tab.pane);
    for (const xscene::scene::SplitPane& split: tab.splits)
        pane(words, lines, split.direction == xscene::scene::SplitDirection::Down ? words.down : words.right, split.pane);
}

_nodiscard std::string xscene::scene::printable(std::string_view text)
{
    static constexpr std::string_view DIGITS = "0123456789abcdef";
    std::string out;

    for (const char c: text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (byte >= 0x20 && byte != 0x7f) out += c;
        else out += {'\\', 'x', DIGITS[byte >> 4], DIGITS[byte & 0xf]};
    }
    return out;
}

_nodiscard std::vector<std::string> xscene::scene::describe_scene(const xscene::scene::Scene& scene, const x::design::Language language)
{
    const Words& words = language == x::design::Language::Fr ? FRENCH : ENGLISH;
    std::vector<std::string> lines;

    if (!scene.description.empty()) lines.push_back(xscene::scene::printable(scene.description));
    if (scene.closeOthers) lines.push_back(words.closes + (scene.keep.empty() ? std::string(words.nothing) : join(scene.keep, ", ")) + ")");

    // Terminals
    for (std::size_t i = 0; i < scene.terminals.size(); ++i) {
        const xscene::scene::Terminal& terminal = scene.terminals[i];
        std::string label = "terminal " + std::to_string(i + 1);
        if (!terminal.app.empty()) label += " (" + xscene::scene::printable(terminal.app) + ")";
        if (!terminal.tmux.empty()) label += " tmux " + xscene::scene::printable(terminal.tmux);
        tab(words, lines, label + placement(words, terminal.place), terminal.main);
        for (const xscene::scene::Tab& next: terminal.tabs)
            tab(words, lines, words.tab, next);
    }

    // Applications
    for (const xscene::scene::App& app: scene.apps) {
        std::string line = words.app + xscene::scene::printable(app.id);
        for (const std::vector<std::string>* items: {&app.files, &app.urls, &app.args})
            if (!items->empty()) line += " " + join(*items, " ");
        if (!app.cwd.empty()) line += words.in + xscene::scene::printable(app.cwd);
        lines.push_back(line + placement(words, app.place));
    }

    // Macros
    for (const xscene::scene::Macro& macro: scene.macros) {
        lines.push_back("macro " + xscene::scene::printable(macro.name) + (macro.after.empty() ? "" : words.after + xscene::scene::printable(macro.after) + ")"));
        for (const std::string& step: macro.keys)
            lines.push_back("      " + xscene::scene::printable(step));
    }
    return lines;
}
