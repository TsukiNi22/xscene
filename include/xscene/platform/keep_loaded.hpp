/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file keep_loaded.hpp

File Description:
##  Shared library which has to stay until the process ends
\**************************************************************/

#ifndef XSCENE_KEEPLOADED_H
    #define XSCENE_KEEPLOADED_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Platform
    #include <utils/utils.hpp> // _unused, utils::platform::dlopen, RTLD_NOW, RTLD_NODELETE

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* FUNCTION */

// libx 0.8.0 unloads an X extension library before it closes the display which holds the closing function of
// that library: a crash when the program ends. Loaded once with RTLD_NODELETE, it is never unloaded
inline void keep_loaded(_unused const char* library)
{
    #ifndef _WIN32
        (void)utils::platform::dlopen(library, RTLD_NOW | RTLD_NODELETE); // xstyle: ignore LU-SYSCALL (SharedObject has no flag)
    #endif
}

} // namespace end

#endif /* XSCENE_KEEPLOADED_H */
