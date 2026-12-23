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
    #include "xscene/core/startup/XdgStartup.hpp" // xscene::startup::XdgStartup
    #include "xscene/core/manage/Manager.hpp"     // xscene::manage::Manager
    #include "Fakes.hpp"                          // xscene::testing::FakeLauncher, FakeDesktop, FakeKeyboard, FakeProcesses
    #include <x/testkit/Sandbox.hpp>              // x::testkit::Sandbox
    #include <optional>                           // std::optional
    #include <fstream>                            // std::ofstream
    #include <chrono>                             // std::chrono::milliseconds
    #include <string>                             // std::string

namespace xscene::testing { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ManagerBench {
    x::testkit::Sandbox sandbox;
    xscene::testing::FakeLauncher launcher;
    xscene::testing::FakeDesktop desktop;
    xscene::testing::FakeKeyboard keyboard;
    xscene::testing::FakeProcesses processes;
    bool tmux = false; // the application runs inside a session of tmux
    xscene::startup::XdgStartup startup{{sandbox.path("autostart"), {sandbox.path("system")}, sandbox.path("state") / "startup"}};
    xscene::manage::Manager manager{
        {launcher, desktop, keyboard, processes, startup, [this](std::string_view name) -> std::optional<std::string> {
            // The applications of the computer are not looked at
            if (name == "XDG_DATA_DIRS") return this->sandbox.path("data").string();
            if (name == "EDITOR") return "ed";
            if (name == "TMUX" && this->tmux) return "server";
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

    // The same, read and agreed to
    void approved(const std::string& name, const std::string& content = "[[app]]\nid = \"editor\"\n")
    {
        this->manager.create(name);
        this->write(name, content);
        this->manager.approve(this->manager.review(name));
    }

    // Every program started from now on is a process with one window of its name
    void opening(void)
    {
        this->launcher.onStart = [this](const xscene::system::Launch& launch, const long long pid) {
            (void)this->desktop.open(launch.argv.front(), pid);
            this->processes.add(pid, 1, launch.argv.front());
        };
    }

    // ---------- Constructor --------- //
    ManagerBench(void)
    {
        this->launcher.programs = {"editor", "kitty"};
    }
};

} // namespace end

#endif /* XSCENE_TESTS_MANAGERBENCH_H */
