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
##  @file IDesktop.hpp

File Description:
##  Interface of the windows of the desktop
\**************************************************************/

#ifndef XSCENE_IDESKTOP_H
    #define XSCENE_IDESKTOP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "xscene/core/system/SystemType.hpp" // xscene::system::Window
    #include <x/desktop/geometry.hpp>            // x::desktop::Rect
    #include <cstdint>                           // std::uint64_t
    #include <string>                            // std::string
    #include <vector>                            // std::vector

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * A desktop whose windows cannot be reached is not available(): scenes still start programs,
 * without positions nor closing of windows. error() says why
*/
class IDesktop {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual bool available(void) const = 0;
        _nodiscard virtual std::string name(void) const = 0; // backend ("gnome-shell", "kwin"...)
        _nodiscard virtual std::string error(void) const = 0;
        _nodiscard virtual std::vector<xscene::system::Window> list(void) = 0;
        virtual bool place(const std::uint64_t id, const x::desktop::Rect& frame) = 0;
        virtual bool moveToWorkspace(const std::uint64_t id, const int workspace) = 0;
        virtual bool activate(const std::uint64_t id) = 0;
        virtual bool close(const std::uint64_t id) = 0; // asks, the application may keep it

        // ----------- Destructor --------- //
        virtual ~IDesktop() = default;
};

} // namespace end

#endif /* XSCENE_IDESKTOP_H */
