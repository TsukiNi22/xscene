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
##  @file ICapture.hpp

File Description:
##  The keys pressed anywhere on the desktop, behind an interface for the tests
\**************************************************************/

#ifndef XSCENE_ICAPTURE_H
    #define XSCENE_ICAPTURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <optional>        // std::optional
    #include <string>          // std::string
    #include <chrono>          // std::chrono::milliseconds

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Captured {
    std::string code; // KeyboardEvent.code of the key
    std::string text; // what the layout types with shift and AltGr, "" = not a character
    bool ctrl = false;
    bool alt = false; // not AltGr
    bool shift = false;
    bool meta = false;
};

//----------------------------------------------------------------//
/* CLASS */
class ICapture {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual bool available(void) = 0; // the capture starts with the first call
        _nodiscard virtual std::string error(void) const = 0; // why not available, "" = no failure
        // The next key pressed (never the releases), nullopt: none during this time
        _nodiscard virtual std::optional<xscene::system::Captured> next(const std::chrono::milliseconds timeout) = 0;

        // ----------- Destructor --------- //
        virtual ~ICapture() = default;
};

} // namespace end

#endif /* XSCENE_ICAPTURE_H */
