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
##  @file main.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
#endif
#include <utils/utils.hpp>
#include "xscene/app/Xscene.hpp"
#include <x/app/run.hpp>
#ifdef _WIN32
    #include <windows.h>
#endif

_cold int main(int argc, char* argv[])
{
    #ifdef _WIN32
        // What is printed is UTF-8, as the manifest says of the arguments and paths
        (void)::SetConsoleOutputCP(CP_UTF8);
    #endif

    // Init core class ...
    xscene::Xscene core;

    // Call to the main endpoint, what it throws is printed
    return x::app::run_main("xscene", [&] {
        core.init(argc, argv);
        core.run();
        return core.exit();
    });
}
