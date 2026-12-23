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
##  @file folders.hpp

File Description:
##  Folders written in a scene
\**************************************************************/

#ifndef XSCENE_FOLDERS_H
    #define XSCENE_FOLDERS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string

namespace xscene::scene { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// "" is the parent folder, "~" the home, a relative path starts from the parent
_nodiscard std::filesystem::path resolve_folder(const std::string& folder, const std::filesystem::path& parent);

} // namespace end

#endif /* XSCENE_FOLDERS_H */
