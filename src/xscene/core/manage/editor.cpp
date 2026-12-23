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
##  @file editor.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/app/DesktopEntry.hpp"
#include "xscene/core/manage/editor.hpp"
#include <optional>
#include <string>
#include <vector>

_nodiscard std::vector<std::string> xscene::manage::editor_command(const x::app::Environment& environment, const xscene::system::ILauncher& launcher, const bool windows)
{
    for (const char* variable: {"VISUAL", "EDITOR"}) {
        const std::optional<std::string> value = environment(variable);
        if (!value.has_value()) continue;
        std::vector<std::string> command = xscene::app::split_exec(*value); // may hold arguments: "code -w"
        if (!command.empty()) return command;
    }

    for (const std::string& editor: windows ? std::vector<std::string>{"notepad"}: std::vector<std::string>{"nano", "vim", "vi"})
        if (launcher.find(editor).has_value()) return {editor};
    return {};
}
