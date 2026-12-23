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
##  @file resolve.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/folders.hpp"
#include "xscene/core/app/resolve.hpp"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// Programs which only start another one: their name is not the one of the window
static bool wrapper(const std::string& program)
{
    return program == "env" || program == "sh" || program == "bash" || program == "flatpak" || program == "snap";
}

xscene::app::AppPlan xscene::app::plan_app(const xscene::scene::App& app, const xscene::app::AppCatalog& catalog, const xscene::system::ILauncher& launcher, const std::filesystem::path& home)
{
    const std::optional<xscene::app::DesktopEntry> entry = catalog.find(app.id);
    xscene::app::AppPlan plan;
    std::vector<std::string> items;

    for (const std::string& file: app.files)
        items.push_back(xscene::scene::resolve_folder(file, home).string());
    items.insert(items.end(), app.urls.begin(), app.urls.end());

    std::vector<std::vector<std::string>> commands;
    std::string folder = app.cwd;
    if (entry.has_value()) {
        commands = xscene::app::exec_commands(*entry, items);
        if (folder.empty()) folder = entry->folder;
        plan.names.push_back(entry->id);
        if (!entry->wmClass.empty()) plan.names.push_back(entry->wmClass);
    } else {
        const std::string program = app.id.starts_with("~") ? xscene::scene::resolve_folder(app.id, home).string() : app.id;
        commands = {{program}};
        commands.front().insert(commands.front().end(), items.begin(), items.end());
    }
    if (commands.empty() || commands.front().empty() || !launcher.find(commands.front().front()).has_value()) {
        plan.error = entry.has_value() ? "its program is not installed" : "not installed";
        return plan;
    }

    const std::string program = std::filesystem::path(commands.front().front()).stem().string();
    if (!wrapper(program)) plan.names.push_back(program);
    for (std::vector<std::string>& command: commands) {
        command.insert(command.end(), app.args.begin(), app.args.end());
        plan.launches.push_back({command, xscene::scene::resolve_folder(folder, home).string(), {}});
    }
    return plan;
}
