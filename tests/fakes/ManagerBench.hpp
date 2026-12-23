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
##  @file ManagerBench.hpp

File Description:
##  A manager over the fake system, its files in a sandbox
\**************************************************************/

#ifndef XSCENE_TESTS_MANAGERBENCH_H
    #define XSCENE_TESTS_MANAGERBENCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "xscene/core/manage/Manager.hpp"   // xscene::manage::Manager
    #include "Fakes.hpp"                        // xscene::testing::FakeLauncher, FakeDesktop, FakeProcesses
    #include <x/testkit/Sandbox.hpp>            // x::testkit::Sandbox
    #include <optional>                         // std::optional
    #include <fstream>                          // std::ofstream
    #include <chrono>                           // std::chrono::milliseconds
    #include <string>                           // std::string

namespace xscene::testing { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ManagerBench {
    x::testkit::Sandbox sandbox;
    xscene::testing::FakeLauncher launcher;
    xscene::testing::FakeDesktop desktop;
    xscene::testing::FakeProcesses processes;
    xscene::manage::Manager manager{
        {launcher, desktop, processes, [this](std::string_view name) -> std::optional<std::string> {
            // The applications of the computer are not looked at
            if (name == "XDG_DATA_DIRS") return this->sandbox.path("data").string();
            if (name == "EDITOR") return "ed";
            return std::nullopt;
        }, [](const std::chrono::milliseconds) {}},
        {sandbox.path("config"), sandbox.path("state"), sandbox.path("home")},
    };

    // ------------ Function ---------- //
    // A scene written by something else than xscene, of one application
    void write(const std::string& name, const std::string& content = "[[app]]\nid = \"editor\"\n") const
    {
        std::ofstream(this->manager.file(name)) << content;
    }

    // ---------- Constructor --------- //
    ManagerBench(void)
    {
        this->launcher.programs = {"editor", "kitty"};
    }
};

} // namespace end

#endif /* XSCENE_TESTS_MANAGERBENCH_H */
