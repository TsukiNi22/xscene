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
##  @file DesktopAdapter.hpp

File Description:
##  Windows of the desktop, through libx
\**************************************************************/

#ifndef XSCENE_DESKTOPADAPTER_H
    #define XSCENE_DESKTOPADAPTER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xscene/core/system/IDesktop.hpp" // xscene::system::IDesktop
    #include <x/desktop/window/IWindows.hpp>   // x::desktop::IWindows, WindowsOptions
    #include <utility>                         // std::move
    #include <memory>                          // std::unique_ptr
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::desktop::WindowsOptions windows_options(void); // session of this computer, extension of xscene

//----------------------------------------------------------------//
/* CLASS */
/*
 * The one place where the windows of libx are used, with what it is asked to add:
 * the workspace of a window, its move and the focused one
*/
class DesktopAdapter final: public xscene::system::IDesktop {
    private:
        std::unique_ptr<x::desktop::IWindows> _windows; // nullptr: not reachable
        std::string _error;
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<xscene::system::Window> list(void) override;

        // ------------ Function ---------- //
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override {return this->_windows && this->_windows->place(id, frame);};
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override {return this->_windows && this->_windows->moveToWorkspace(id, workspace);};
        bool activate(const std::uint64_t id) override {return this->_windows && this->_windows->activate(id);};
        bool close(const std::uint64_t id) override    {return this->_windows && this->_windows->close(id);};
        /* getter */
        _nodiscard inline bool available(void) const override    {return this->_windows != nullptr;};
        _nodiscard inline std::string name(void) const override  {return this->_windows ? this->_windows->name() : "none";};
        _nodiscard inline std::string error(void) const override {return this->_error;};

        // ---------- Constructor --------- //
        explicit DesktopAdapter(const x::desktop::WindowsOptions& options = xscene::platform::windows_options());
        explicit DesktopAdapter(std::unique_ptr<x::desktop::IWindows> windows): _windows{std::move(windows)} { /* Nothing */ }; // a test
};

} // namespace end

#endif /* XSCENE_DESKTOPADAPTER_H */
