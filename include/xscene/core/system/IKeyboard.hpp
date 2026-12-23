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
##  @file IKeyboard.hpp

File Description:
##  Keys and text sent to the focused window
\**************************************************************/

#ifndef XSCENE_IKEYBOARD_H
    #define XSCENE_IKEYBOARD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class IKeyboard {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual bool available(void) = 0; // the device is opened by the first call
        _nodiscard virtual std::string error(void) const = 0; // why not available, or of the last failure
        virtual bool press(const std::vector<std::string>& keys) = 0; // names of a combination, held together
        virtual bool type(std::string_view text) = 0; // UTF-8

        // ----------- Destructor --------- //
        virtual ~IKeyboard() = default;
};

} // namespace end

#endif /* XSCENE_IKEYBOARD_H */
