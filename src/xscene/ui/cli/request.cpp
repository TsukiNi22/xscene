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
##  @file request.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Arguments
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/cli/request.hpp"
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include <array>

struct CommandSpec {
    const char* name;
    const char* usage; // of its targets, "" = none
    std::size_t least; // number of targets
    std::size_t most;
};

static constexpr std::array<CommandSpec, 16> COMMANDS = {{
    {"list", "", 0, 0}, {"show", "<scene>", 1, 1}, {"new", "<scene>", 1, 1}, {"edit", "<scene>", 1, 1}, {"load", "<scene>", 1, 1},
    {"remove", "<scene>", 1, 1}, {"import", "<file>", 1, 1}, {"trust", "<scene>", 1, 1}, {"snapshot", "<scene>", 1, 1},
    {"close", "<scene>", 1, 1}, {"restore", "", 0, 0}, {"watch", "", 0, 0}, {"auto", "<on|off>", 1, 1},
    {"startup", "[list|disable <name>|enable <name>|restore]", 0, 2}, {"login", "[on|off|cancel]", 0, 1},
    {"record", "<scene>", 1, 1},
}};

static constexpr const char* DESCRIPTION =
    "Scenes of a working setup: terminals, applications and macros opened by one command.\n"
    "Commands:\n"
    "  xscene                      the list of the scenes, in the terminal\n"
    "  xscene --gui                the window of the scenes and its tray icon\n"
    "  xscene list                 the scenes\n"
    "  xscene show <scene>         what a scene opens and runs\n"
    "  xscene new <scene>          a starting scene\n"
    "  xscene edit <scene>         open a scene in $EDITOR\n"
    "  xscene load <scene>         open its terminals and applications (--dry-run: only say what)\n"
    "  xscene close <scene>        close what the scene opened, asked first (--yes: not asked)\n"
    "  xscene snapshot <scene>     save what is open now (--dry-run: only say what, --yes: replace)\n"
    "  xscene remove <scene>       delete a scene, asked first (--yes: not asked)\n"
    "  xscene import <file>        add a scene from elsewhere, shown and approved (--name)\n"
    "  xscene trust <scene>        show and approve a changed scene\n"
    "  xscene restore              open again what was there before the last restart\n"
    "  xscene watch                save what is open every few minutes, until stopped\n"
    "  xscene auto <on|off>        do it from the start of the session, or no more\n"
    "  xscene startup              what starts with the session\n"
    "  xscene startup disable <n>  stop one from starting (enable <n> puts it back, restore: all)\n"
    "  xscene login                close the applications of login.close, after login.delay seconds\n"
    "  xscene login <on|off>       do it at each start of the session, or no more\n"
    "  xscene login cancel         stop the countdown of a login\n"
    "  xscene record <scene>       type in a terminal, save it as a macro (--name, --after), Ctrl+] stops\n"
    "  xscene record <s> --global  the same in any window (X11 and Windows), record.stop_key stops";

_nodiscard static bool takes_value(const std::string& argument)
{
    return argument == "--name" || argument == "--after" || argument == "--completion";
}

void xscene::ui::cli::setup_parser(utils::arguments::ArgParser& parser)
{
    parser.setBinary("xscene");
    parser.setDescription(DESCRIPTION);
    parser.setDefaultUsage();
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
    parser.setFlag("dry-run", {"", "", "dry-run", ""}, {}, "load, close, restore, snapshot, login: say what would be done, nothing is started, closed or saved");
    parser.setFlag("name", {"", "", "name", ""}, {{"scene", true, utils::arguments::defaultTrueParsingHook}}, "import: name of the new scene (default: the file name); record: of the macro");
    parser.setFlag("after", {"", "", "after", ""}, {{"item", true, utils::arguments::defaultTrueParsingHook}}, "record: play the macro after terminal:<n> or app:<id> (default: the first terminal)");
    parser.setFlag("global", {"", "", "global", ""}, {}, "record: the keys of any window, shown in a small window (not on Wayland)");
    parser.setFlag("background", {"", "", "background", ""}, {}, "--gui: start in the tray, without the window");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "remove, snapshot, close, restore: do not ask (nothing is ever forced)");
}

_nodiscard xscene::ui::cli::Request xscene::ui::cli::parse_request(const utils::arguments::ArgParser& parser, const int argc, const char* const argv[])
{
    xscene::ui::cli::Request request;
    std::vector<std::string> flags;
    std::vector<const char*> pointers;

    // Command and targets: the words that are neither a flag nor the value of one; the parser only sees the flags
    if (argc > 0) flags.emplace_back(argv[0]);
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        const bool value = flags.size() > 1 && takes_value(flags.back());
        if (!value && !argument.starts_with('-')) {
            if (request.command.empty()) request.command = argument;
            else request.targets.push_back(argument);
            continue;
        }
        flags.push_back(argument);
    }

    for (const std::string& flag: flags)
        pointers.push_back(flag.c_str());
    const utils::arguments::ParsedUsages usages = parser.parse(static_cast<int>(pointers.size()), pointers.data());
    request.common = x::app::read_common(usages);
    for (const auto &[id, _, options]: usages.front().arguments) {
        if (id == "dry-run") request.dryRun = true;
        else if (id == "yes") request.yes = true;
        else if (id == "background") request.background = true;
        else if (id == "global") request.global = true;
        else if (id == "name" && !options.empty()) request.name = options.front();
        else if (id == "after" && !options.empty()) request.after = options.front();
    }

    if (request.command.empty()) return request;
    const auto spec = std::ranges::find_if(COMMANDS, [&](const CommandSpec& command) {return request.command == command.name;});
    if (spec == COMMANDS.end()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown command '" + request.command + "', see xscene --help");
    if (request.targets.size() < spec->least || request.targets.size() > spec->most)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xscene " + request.command + (spec->most != 0 ? std::string(" ") + spec->usage : ""));
    return request;
}

_nodiscard x::app::Completion xscene::ui::cli::completion(void)
{
    x::app::Completion completion;

    completion.program = "xscene";
    for (const CommandSpec& command: COMMANDS)
        completion.commands.emplace_back(command.name);
    completion.values["completion"] = {"bash", "zsh", "fish"};
    return completion;
}
