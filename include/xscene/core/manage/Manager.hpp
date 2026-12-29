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
##  @file Manager.hpp

File Description:
##  What the interfaces do with the scenes: list, approve, create, edit, load, remove
\**************************************************************/

#ifndef XSCENE_MANAGER_H
    #define XSCENE_MANAGER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "xscene/core/settings/Settings.hpp"  // xscene::settings::Settings
    #include "xscene/core/system/IProcesses.hpp"  // xscene::system::IProcesses
    #include "xscene/core/startup/IStartup.hpp"   // xscene::startup::IStartup
    #include "xscene/core/system/ILauncher.hpp"   // xscene::system::ILauncher
    #include "xscene/core/system/IKeyboard.hpp"   // xscene::system::IKeyboard
    #include "xscene/core/scene/SceneStore.hpp"   // xscene::scene::SceneStore
    #include "xscene/core/system/IDesktop.hpp"    // xscene::system::IDesktop
    #include "xscene/core/app/AppCatalog.hpp"     // xscene::app::AppCatalog
    #include "xscene/core/manage/editor.hpp"      // xscene::manage::editor_command
    #include "xscene/core/apply/Session.hpp"      // xscene::apply::Session
    #include "xscene/core/apply/Loader.hpp"       // xscene::apply::Sleep, Progress
    #include "xscene/core/apply/Closer.hpp"       // xscene::apply::Closer, Target
    #include "xscene/core/apply/Record.hpp"       // xscene::apply::Record, RecordStore
    #include "xscene/core/scene/Trust.hpp"        // xscene::scene::Trust
    #include <x/app/doctor/Doctor.hpp>            // x::app::Doctor
    #include <x/desktop/session.hpp>              // x::desktop::Compositor
    #include <x/app/environment.hpp>              // x::app::Environment
    #include <x/design/Texts.hpp>                 // x::design::Language
    #include <filesystem>                         // std::filesystem::path
    #include <functional>                         // std::function
    #include <optional>                           // std::optional
    #include <string>                             // std::string
    #include <vector>                             // std::vector

namespace xscene::manage { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ManagerOptions {
    std::filesystem::path config; // scenes and settings
    std::filesystem::path state; // approvals, what was opened, automatic snapshot
    std::filesystem::path home;
    std::string shell = "/bin/sh"; // of the panes
    x::desktop::Compositor compositor = x::desktop::Compositor::Unknown;
    bool windows = false;
    x::design::Language language = x::design::Language::En; // of the lines of a review
};

struct ManagerContext {
    xscene::system::ILauncher& launcher;
    xscene::system::IDesktop& desktop;
    xscene::system::IKeyboard& keyboard; // of the macros
    xscene::system::IProcesses& processes;
    xscene::startup::IStartup& startup;
    x::app::Environment environment;
    xscene::apply::Sleep sleep;
};

// A scene as it is now: what has to be shown before it is approved
struct Review {
    std::string name;
    std::string content; // of the file, given back to approve()
    std::vector<std::string> lines; // what it opens, runs and types
    bool approved = false;
    bool changed = false; // approved once, then edited
};

//----------------------------------------------------------------//
/* CLASS */
class Manager {
    private:
        xscene::manage::ManagerContext _context;
        xscene::manage::ManagerOptions _options;
        xscene::scene::SceneStore _store;
        xscene::scene::Trust _trust;
        xscene::app::AppCatalog _catalog;
        xscene::apply::RecordStore _records;
        xscene::apply::Session _session;

        // ---------- Pre-Function -------- //
        // Parse exactly this content: what is shown is what will be approved
        _nodiscard xscene::scene::Scene parse_(const std::string& name, const std::string& content) const;
        _nodiscard xscene::manage::Review review_(const std::string& name, const std::string& content) const;
        _nodiscard xscene::apply::LoadReport run_(const xscene::scene::Scene& scene, const bool dryRun, xscene::apply::Progress progress);
        void remember_(const std::string& name, const xscene::apply::LoadReport& report); // what a load opened
    public:
        // ---------- Pre-Function -------- //
        /* reading */
        // A file from elsewhere, read but not added. Throws when the name is already taken
        _nodiscard xscene::manage::Review reviewFile(const std::filesystem::path& file, const std::string& name) const;
        /* writing */
        void add(const xscene::manage::Review& review) const; // write the reviewed file and approve it
        void create(const std::string& name) const; // a starting scene, throws when the name is taken
        // Run the editor of the user; the approval of an approved scene follows the edit
        void edit(const std::string& name);
        void remove(const std::string& name) const; // the scene and its approval: ask before
        /* recording */
        // What a recorded macro comes after: the asked item, else the first terminal (global: after nothing). Throws
        _nodiscard std::string macroAfter(const std::string& name, const std::string& after, const bool global) const;
        // The name asked for, or the first free "recorded-<n>"
        _nodiscard std::string macroName(const std::string& name, const std::string& wanted) const;
        // Add the macro, or replace the one of the same name; an approved scene stays approved: show its steps before
        void saveMacro(const std::string& name, const xscene::scene::Macro& macro);
        /* loading: throws InvalidArgument when the scene is not approved (never needed with dryRun) */
        _nodiscard xscene::apply::LoadReport load(const std::string& name, const bool dryRun, xscene::apply::Progress progress = {});
        /* closing: the caller asks the user before closer().close(), and again before force() */
        // What a load of this scene would ask to close, empty unless the scene asks for it
        _nodiscard std::vector<xscene::apply::Target> others(const std::string& name) const;
        // What the loads of this scene opened and is still there
        _nodiscard xscene::apply::Record opened(const std::string& name) const;
        _nodiscard xscene::apply::Closer closer(void) const;
        /* login */
        // What the login rules (login.close of the settings) would ask to close now
        _nodiscard std::vector<xscene::apply::Target> loginTargets(void) const;
        // Wait login.delay seconds, tick is given the seconds left. False: cancelLogin() was called meanwhile
        _nodiscard bool waitLogin(const std::function<void(const int)>& tick = {});
        void armLogin(void) const; // a countdown starts: the cancel of an earlier one is forgotten
        _nodiscard bool loginCancelled(void) const; // of the countdown armed, true once
        void cancelLogin(void) const; // of the countdown running, in this process or another one
        /* automatic snapshot */
        bool saveSession(void); // false: the windows cannot be listed, or there is none
        _nodiscard xscene::apply::LoadReport restore(const bool dryRun, xscene::apply::Progress progress = {}); // throws when there is nothing
        void setAutoSnapshot(const bool enabled) const; // of the settings
        /*
         * The current desktop as a scene, approved since it is made here. An approved scene of the same name keeps
         * its description, keep list and macros. Throws when it exists, without overwrite nor dryRun
        */
        _nodiscard xscene::scene::Scene snapshot(const std::string& name, const bool overwrite, const bool dryRun);
        /* checks of --doctor */
        void addChecks(x::app::Doctor& doctor) const;

        // ------------ Function ---------- //
        _nodiscard inline xscene::settings::Settings settings(void) const                 {return xscene::settings::load_settings(this->_options.config / "settings.toml");};
        _nodiscard inline xscene::manage::Review review(const std::string& name) const    {return this->review_(name, this->_store.content(name));};
        _nodiscard inline std::vector<std::string> editorCommand(void) const              {return xscene::manage::editor_command(this->_context.environment, this->_context.launcher, this->_options.windows);};
        inline void approve(const xscene::manage::Review& review) const                   {this->_trust.approve(review.name, review.content);};
        inline void describeIn(const x::design::Language language)                        {this->_options.language = language;}; // set by a translated interface
        _nodiscard inline std::optional<xscene::scene::Scene> previousSession(void) const {return this->_session.previous(this->_context.processes.boot());};
        _nodiscard inline bool sessionDismissed(void) const                               {return this->_session.dismissed();};
        inline void dismissSession(void) const {this->_session.dismiss();};
        inline void forgetSession(void) const  {this->_session.forget();};
        /* getter */
        _nodiscard inline xscene::startup::IStartup& startup(void) const            {return this->_context.startup;};
        _nodiscard inline std::vector<std::string> names(void) const                {return this->_store.names();};
        _nodiscard inline std::filesystem::path file(const std::string& name) const {return this->_store.file(name);};
        _nodiscard inline bool contains(const std::string& name) const              {return this->_store.contains(name);};
        _nodiscard inline xscene::scene::Scene scene(const std::string& name) const {return this->_store.load(name);};
        _nodiscard inline const xscene::manage::ManagerOptions& options(void) const {return this->_options;};

        // ---------- Constructor --------- //
        Manager(xscene::manage::ManagerContext context, xscene::manage::ManagerOptions options);
};

} // namespace end

#endif /* XSCENE_MANAGER_H */
