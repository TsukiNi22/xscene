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
##  @file KeyboardAdapter.hpp

File Description:
##  Keyboard of libx behind the interface of xscene
\**************************************************************/

#ifndef XSCENE_KEYBOARDADAPTER_H
    #define XSCENE_KEYBOARDADAPTER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/IKeyboard.hpp" // xscene::system::IKeyboard
    #include <x/desktop/input/IInjector.hpp>    // x::desktop::IInjector
    #include <string_view>                      // std::string_view
    #include <memory>                           // std::unique_ptr
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// The virtual device is only created when a macro needs it
class KeyboardAdapter final: public xscene::system::IKeyboard {
    private:
        std::unique_ptr<x::desktop::IInjector> _injector; // nullptr: not opened, or none works
        std::string _error;
        bool _tried = false;

        // ---------- Pre-Function -------- //
        _nodiscard std::string code_(const std::string& name) const; // "" = not on this layout
    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool available(void) override;
        bool press(const std::vector<std::string>& keys) override;
        bool type(std::string_view text) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::string error(void) const override {return this->_error;};
};

} // namespace end

#endif /* XSCENE_KEYBOARDADAPTER_H */
