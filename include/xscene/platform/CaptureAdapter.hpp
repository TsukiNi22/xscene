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
##  @file CaptureAdapter.hpp

File Description:
##  Global key capture of libx (X11 and Windows, Wayland gives none)
\**************************************************************/

#ifndef XSCENE_CAPTUREADAPTER_H
    #define XSCENE_CAPTUREADAPTER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xscene/core/system/ICapture.hpp" // xscene::system::ICapture, Captured
    #include <x/desktop/input/ICapture.hpp>    // x::desktop::ICapture
    #include <optional>                        // std::optional
    #include <memory>                          // std::unique_ptr
    #include <string>                          // std::string

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Nothing is read from the keyboard before the first call, and nothing after its destruction
class CaptureAdapter final: public xscene::system::ICapture {
    private:
        std::unique_ptr<x::desktop::ICapture> _capture; // nullptr: not started, or nothing can
        std::string _error;
        bool _tried = false;
    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool available(void) override;
        _nodiscard std::optional<xscene::system::Captured> next(const std::chrono::milliseconds timeout) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::string error(void) const override {return this->_capture != nullptr ? this->_capture->error() : this->_error;};
};

} // namespace end

#endif /* XSCENE_CAPTUREADAPTER_H */
