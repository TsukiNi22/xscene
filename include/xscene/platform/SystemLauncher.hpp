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
##  @file SystemLauncher.hpp

File Description:
##  Programs of the computer
\**************************************************************/

#ifndef XSCENE_SYSTEMLAUNCHER_H
    #define XSCENE_SYSTEMLAUNCHER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "xscene/core/system/ILauncher.hpp" // xscene::system::ILauncher
    #include <x/app/doctor/Doctor.hpp>          // x::app::find_program
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <optional>                         // std::optional

namespace xscene::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class SystemLauncher final: public xscene::system::ILauncher {
    public:
        // ---------- Pre-Function -------- //
        long long start(const xscene::system::Launch& launch) override;
        // Short commands of the PATH: the folder and the variables of the launch are not used
        xscene::system::RunResult run(const xscene::system::Launch& launch) override;
        int attach(const xscene::system::Launch& launch) override;

        // ------------ Function ---------- //
        std::optional<std::filesystem::path> find(std::string_view program) const override {return x::app::find_program(program);};
};

} // namespace end

#endif /* XSCENE_SYSTEMLAUNCHER_H */
