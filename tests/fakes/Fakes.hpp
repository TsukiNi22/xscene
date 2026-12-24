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
##  @file Fakes.hpp

File Description:
##  Fake system of the tests: nothing is started, no window of the computer is read or touched
\**************************************************************/

#ifndef XSCENE_TESTS_FAKES_H
    #define XSCENE_TESTS_FAKES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "xscene/core/system/IProcesses.hpp"  // xscene::system::IProcesses
    #include "xscene/core/system/IKeyboard.hpp"   // xscene::system::IKeyboard
    #include "xscene/core/system/ILauncher.hpp"   // xscene::system::ILauncher
    #include "xscene/core/system/ICapture.hpp"    // xscene::system::ICapture, Captured
    #include "xscene/core/system/IDesktop.hpp"    // xscene::system::IDesktop
    #include <functional>                         // std::function
    #include <filesystem>                         // std::filesystem::path
    #include <algorithm>                          // std::ranges::any_of
    #include <optional>                           // std::optional
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <deque>                              // std::deque
    #include <set>                                // std::set

namespace xscene::testing { // namespace start

//----------------------------------------------------------------//
/* FUNCTION */

// A resolved path is written as this system does: with backslashes on Windows
_nodiscard inline std::string native(std::filesystem::path path) {return path.make_preferred().string();};

//----------------------------------------------------------------//
/* CLASS */

// Records what would be run; the hooks play the part of the programs
class FakeLauncher final: public xscene::system::ILauncher {
    public:
        std::set<std::string> programs; // installed ones
        std::vector<xscene::system::Launch> started;
        std::vector<xscene::system::Launch> ran;
        std::vector<xscene::system::Launch> attached;
        std::function<xscene::system::RunResult(const xscene::system::Launch&)> onRun; // none: success, no output
        std::function<void(const xscene::system::Launch&, long long)> onStart; // <launch, pid>
        std::function<int(const xscene::system::Launch&)> onAttach; // none: 0
        long long pid = 100; // of the next program

        // ------------ Function ---------- //
        std::optional<std::filesystem::path> find(std::string_view program) const override
        {
            if (!this->programs.contains(std::string(program))) return std::nullopt;
            return std::filesystem::path("/usr/bin") / program;
        }

        long long start(const xscene::system::Launch& launch) override
        {
            const long long current = this->pid++;

            this->started.push_back(launch);
            if (this->onStart) this->onStart(launch, current);
            return current;
        }

        xscene::system::RunResult run(const xscene::system::Launch& launch) override
        {
            this->ran.push_back(launch);
            return this->onRun ? this->onRun(launch) : xscene::system::RunResult{0, ""};
        }

        int attach(const xscene::system::Launch& launch) override
        {
            this->attached.push_back(launch);
            return this->onAttach ? this->onAttach(launch) : 0;
        }
};

// A desktop held in memory
class FakeDesktop final: public xscene::system::IDesktop {
    public:
        std::vector<xscene::system::Window> windows;
        std::vector<std::pair<std::uint64_t, x::desktop::Rect>> placed;
        std::vector<std::pair<std::uint64_t, int>> moved;
        std::vector<std::uint64_t> closed;
        bool reachable = true;
        bool refuses = false; // place and move fail
        std::set<std::uint64_t> kept; // windows which refuse to close
        bool activates = true; // false: the focus is not given
        std::uint64_t next = 1;

        // ------------ Function ---------- //
        std::uint64_t open(const std::string& app, const long long pid = 0, const std::string& title = "")
        {
            this->windows.push_back({this->next, app, title, pid, {}, 1, false});
            return this->next++;
        }

        bool available(void) const override                     {return this->reachable;};
        std::string name(void) const override                   {return "fake";};
        std::string error(void) const override                  {return this->reachable ? "" : "no desktop";};
        std::vector<xscene::system::Window> list(void) override {return this->windows;};
        bool activate(const std::uint64_t id) override
        {
            if (this->activates) this->focus(id);
            return true;
        }

        void focus(const std::uint64_t id)
        {
            for (xscene::system::Window& window: this->windows)
                window.focused = window.id == id;
        }

        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override
        {
            if (this->refuses) return false;
            this->placed.emplace_back(id, frame);
            return true;
        }

        bool moveToWorkspace(const std::uint64_t id, const int workspace) override
        {
            if (this->refuses) return false;
            this->moved.emplace_back(id, workspace);
            return true;
        }

        bool close(const std::uint64_t id) override
        {
            this->closed.push_back(id);
            if (this->kept.contains(id)) return true;
            std::erase_if(this->windows, [id](const xscene::system::Window& window) {return window.id == id;});
            return true;
        }
};

// Records what would be typed
class FakeKeyboard final: public xscene::system::IKeyboard {
    public:
        std::vector<std::vector<std::string>> pressed;
        std::vector<std::string> typed;
        std::function<void(void)> onSend; // plays the part of the application
        bool usable = true;

        // ------------ Function ---------- //
        bool available(void) override          {return this->usable;};
        std::string error(void) const override {return this->usable ? "" : "no keyboard";};

        bool press(const std::vector<std::string>& keys) override
        {
            this->pressed.push_back(keys);
            if (this->onSend) this->onSend();
            return this->usable;
        }

        bool type(std::string_view text) override
        {
            this->typed.emplace_back(text);
            if (this->onSend) this->onSend();
            return this->usable;
        }
};

// Keys given by the test, one at a time
class FakeCapture final: public xscene::system::ICapture {
    public:
        std::deque<xscene::system::Captured> keys;
        bool usable = true;

        // ------------ Function ---------- //
        bool available(void) override          {return this->usable;};
        std::string error(void) const override {return this->usable ? "" : "no capture";};

        std::optional<xscene::system::Captured> next(const std::chrono::milliseconds) override
        {
            if (this->keys.empty()) return std::nullopt;
            const xscene::system::Captured key = this->keys.front();
            this->keys.pop_front();
            return key;
        }
};

// Processes held in memory
class FakeProcesses final: public xscene::system::IProcesses {
    public:
        std::vector<xscene::system::Process> processes;
        std::vector<long long> terminated;
        std::vector<long long> killed;
        long long own = 2; // pid of the application
        std::string booted = "first"; // boot id
        bool stubborn = false; // forced processes stay

        // ------------ Function ---------- //
        void add(const long long pid, const long long parent, const std::string& name, const std::vector<std::string>& command = {}, const std::string& cwd = "")
        {
            this->processes.push_back({pid, parent, name, command, cwd});
        }

        std::vector<xscene::system::Process> list(void) const override {return this->processes;};
        long long self(void) const override                            {return this->own;};
        std::string boot(void) const override                          {return this->booted;};

        bool alive(const long long pid) const override
        {
            return std::ranges::any_of(this->processes, [pid](const xscene::system::Process& process) {return process.pid == pid;});
        }

        bool terminate(const long long pid) override
        {
            this->terminated.push_back(pid);
            return true;
        }

        bool kill(const long long pid) override
        {
            this->killed.push_back(pid);
            if (this->stubborn) return false;
            std::erase_if(this->processes, [pid](const xscene::system::Process& process) {return process.pid == pid;});
            return true;
        }
};

} // namespace end

#endif /* XSCENE_TESTS_FAKES_H */
