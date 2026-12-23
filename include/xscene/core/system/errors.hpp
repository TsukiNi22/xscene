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
##  @file errors.hpp

File Description:
##  Text of an error for the user
\**************************************************************/

#ifndef XSCENE_ERRORS_H
    #define XSCENE_ERRORS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Exception
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard, utils::exception::IException
    #include <string_view>     // std::string_view
    #include <exception>       // std::exception
    #include <string>          // std::string

namespace xscene::system { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// what() of a libutils exception only names its code: the detail is in info()
_nodiscard inline std::string error_text(const std::exception& error)
{
    const utils::exception::IException* detailed = dynamic_cast<const utils::exception::IException*>(&error);

    if (detailed != nullptr && std::string_view(detailed->info()) != "[None]") return detailed->info();
    return error.what();
}

} // namespace end

#endif /* XSCENE_ERRORS_H */
