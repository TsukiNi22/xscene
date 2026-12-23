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
##  @file SystemLauncher.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/platform/SystemLauncher.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <string_view>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

long long xscene::platform::SystemLauncher::start(const xscene::system::Launch& launch)
{
    if (launch.argv.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no program to start");
    const std::vector<std::string> arguments(launch.argv.begin() + 1, launch.argv.end());
    // The one call of the detached start of libx
    return x::app::start_detached(launch.argv.front(), arguments, {launch.folder, launch.environment});
}

xscene::system::RunResult xscene::platform::SystemLauncher::run(const xscene::system::Launch& launch)
{
    if (launch.argv.empty()) return {};
    const std::vector<std::string> arguments(launch.argv.begin() + 1, launch.argv.end());
    const x::app::CommandResult result = x::app::run_command(launch.argv.front(), arguments);
    return {result.code, result.output};
}

int xscene::platform::SystemLauncher::attach(const xscene::system::Launch& launch)
{
    if (launch.argv.empty()) return -1;
    const std::vector<std::string> arguments(launch.argv.begin() + 1, launch.argv.end());
    // The one call of the attached run of libx
    return x::app::run_attached(launch.argv.front(), arguments);
}
