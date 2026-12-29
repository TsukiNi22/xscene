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
##  @file Manager.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/scene/SceneParser.hpp"
#include "xscene/core/terminal/drivers.hpp"
#include "xscene/core/terminal/Opener.hpp"
#include "xscene/core/apply/Snapshot.hpp"
#include "xscene/core/scene/describe.hpp"
#include "xscene/core/manage/Manager.hpp"
#include "xscene/core/system/errors.hpp"
#include "xscene/core/manage/editor.hpp"
#include "xscene/core/macro/Player.hpp"
#include "xscene/core/app/resolve.hpp"
#include <x/app/service/Service.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <charconv>
#include <optional>
#include <cstdint>
#include <utility>
#include <chrono>
#include <string>
#include <vector>

static constexpr std::size_t SCENE_LIMIT = 1024 * 1024; // bytes of a scene file

static constexpr const char* TEMPLATE =
    "# Scene of xscene, opened by \"xscene load\"\n"
    "description = \"\"\n"
    "\n"
    "[[terminal]]\n"
    "cwd = \"~\"\n"
    "# run = [\"echo ready\"]\n"
    "\n"
    "# [[app]]\n"
    "# id = \"org.mozilla.firefox\"\n"
    "# urls = [\"https://example.org\"]\n"
    "# workspace = 2\n";

_nodiscard static std::vector<std::string> preferred_terminals(const xscene::settings::Settings& settings, const x::app::Environment& environment)
{
    std::vector<std::string> preferred;

    if (!settings.terminal.empty()) preferred.push_back(settings.terminal);
    const std::optional<std::string> terminal = environment("TERMINAL");
    if (terminal.has_value() && !terminal->empty()) preferred.push_back(std::filesystem::path(*terminal).filename().string());
    return preferred;
}

_nodiscard xscene::scene::Scene xscene::manage::Manager::parse_(const std::string& name, const std::string& content) const
{
    const std::filesystem::path copy = this->_options.state / "review" / (name + ".toml");
    std::error_code error;

    x::app::check_name(name);
    x::app::make_private_folder(copy.parent_path());
    x::app::write_file(copy, content);
    try {
        xscene::scene::Scene scene = xscene::scene::load_file(copy);
        std::filesystem::remove(copy, error);
        scene.name = name;
        return scene;
    } catch (...) {
        std::filesystem::remove(copy, error);
        throw;
    }
}

_nodiscard xscene::manage::Review xscene::manage::Manager::review_(const std::string& name, const std::string& content) const
{
    const std::optional<std::string> previous = this->_trust.previous(name);
    xscene::manage::Review review{name, content, xscene::scene::describe_scene(this->parse_(name, content), this->_options.language)};

    review.approved = previous.has_value() && *previous == content;
    review.changed = previous.has_value() && *previous != content;
    return review;
}

_nodiscard xscene::manage::Review xscene::manage::Manager::reviewFile(const std::filesystem::path& file, const std::string& name) const
{
    const std::string wanted = name.empty() ? file.stem().string() : name;

    if (this->_store.contains(wanted)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a scene named '" + wanted + "' exists already: remove it or give another --name");
    const std::optional<std::string> content = x::app::read_file(file, SCENE_LIMIT);
    if (!content.has_value()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot read the scene file: " + file.string());
    xscene::manage::Review review = this->review_(wanted, *content);
    review.approved = false; // never seen as this scene, whatever an old one of the same name left
    review.changed = false;
    return review;
}

void xscene::manage::Manager::add(const xscene::manage::Review& review) const
{
    if (this->_store.contains(review.name)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a scene named '" + review.name + "' exists already");
    this->_store.write(review.name, review.content);
    this->approve(review);
}

void xscene::manage::Manager::create(const std::string& name) const
{
    if (this->_store.contains(name)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a scene named '" + name + "' exists already");
    this->_store.write(name, TEMPLATE);
    this->_trust.approve(name, TEMPLATE);
}

void xscene::manage::Manager::edit(const std::string& name)
{
    const bool approved = this->_trust.approved(name, this->_store.content(name));
    std::vector<std::string> command = this->editorCommand();

    if (command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "no editor found, set $EDITOR or edit: " + this->_store.file(name).string());
    command.push_back(this->_store.file(name).string());
    if (this->_context.launcher.attach({command, "", {}}) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "the editor failed: " + command.front());

    // An invalid file is reported here, and left for the next edit
    (void)this->_store.load(name);
    if (approved) this->_trust.approve(name, this->_store.content(name));
}

void xscene::manage::Manager::remove(const std::string& name) const
{
    if (!this->_store.remove(name)) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such scene: " + name);
    this->_trust.forget(name);
    this->_records.remove(name);
}

_nodiscard std::string xscene::manage::Manager::macroAfter(const std::string& name, const std::string& after, const bool global) const
{
    const xscene::scene::Scene scene = this->_store.load(name);

    if (after.empty()) {
        if (global) return "";
        if (!scene.terminals.empty()) return "terminal:1";
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the scene '" + name + "' has no terminal: name the application with --after app:<id>");
    }
    for (std::size_t i = 1; i <= scene.terminals.size(); ++i)
        if (after == "terminal:" + std::to_string(i)) return after;
    if (std::ranges::any_of(scene.apps, [&after](const xscene::scene::App& app) {return after == "app:" + app.id;})) return after;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "nothing is called '" + after + "' in the scene '" + name + "' (terminal:<n> or app:<id>)");
}

_nodiscard std::string xscene::manage::Manager::macroName(const std::string& name, const std::string& wanted) const
{
    if (!wanted.empty()) return wanted;

    const xscene::scene::Scene scene = this->_store.load(name);
    for (std::size_t i = 1;; ++i) {
        const std::string free = "recorded-" + std::to_string(i);
        if (std::ranges::none_of(scene.macros, [&free](const xscene::scene::Macro& macro) {return macro.name == free;})) return free;
    }
}

void xscene::manage::Manager::saveMacro(const std::string& name, const xscene::scene::Macro& macro)
{
    const bool approved = this->_trust.approved(name, this->_store.content(name));
    xscene::scene::Scene scene = this->_store.load(name);
    const auto known = std::ranges::find_if(scene.macros, [&macro](const xscene::scene::Macro& other) {return !macro.name.empty() && other.name == macro.name;});

    if (macro.keys.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a macro needs keys");
    if (known != scene.macros.end()) *known = macro;
    else scene.macros.push_back(macro);
    this->_store.save(name, scene);
    if (approved) this->_trust.approve(name, this->_store.content(name));
}

_nodiscard xscene::apply::LoadReport xscene::manage::Manager::run_(const xscene::scene::Scene& scene, const bool dryRun, xscene::apply::Progress progress)
{
    const xscene::settings::Settings settings = this->settings();
    xscene::terminal::Opener opener(this->_context.launcher, {preferred_terminals(settings, this->_context.environment), this->_options.shell, this->_options.home, this->_options.compositor, this->_options.windows});
    xscene::apply::Loader loader({this->_context.launcher, this->_context.desktop, this->_catalog, opener, this->_context.sleep}, {this->_options.home, std::chrono::seconds(settings.windowTimeout)});

    xscene::macro::Player player({this->_context.desktop, this->_context.keyboard, this->_context.launcher, this->_context.sleep},
        {std::chrono::seconds(settings.windowTimeout), this->_options.shell, this->_options.windows});

    if (progress) loader.onProgress(std::move(progress));
    loader.onMacro([&player](const xscene::scene::Macro& macro, const std::optional<std::uint64_t> window) {return player.play(macro, window);});
    return loader.load(scene, dryRun);
}

void xscene::manage::Manager::remember_(const std::string& name, const xscene::apply::LoadReport& report)
{
    std::vector<xscene::system::Window> windows;
    xscene::apply::Record record = this->opened(name);

    record.boot = this->_context.processes.boot();
    if (this->_context.desktop.available()) windows = this->_context.desktop.list();
    xscene::apply::record_opened(record, report, windows, this->_context.processes.list());
    this->_records.save(name, record);
}

_nodiscard xscene::apply::LoadReport xscene::manage::Manager::load(const std::string& name, const bool dryRun, xscene::apply::Progress progress)
{
    const std::string content = this->_store.content(name);
    xscene::scene::Scene scene;

    if (dryRun) {
        scene = this->_store.load(name);
    } else {
        if (!this->_trust.approved(name, content)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the scene '" + name + "' is not approved: xscene trust " + name);
        // The approved copy is run, a change of the file in between is not
        scene = xscene::scene::load_file(this->_trust.file(name));
        scene.name = name;
    }

    xscene::apply::LoadReport report = this->run_(scene, dryRun, std::move(progress));
    if (dryRun) return report;
    // Everything is open: failing to note it is reported, it does not fail the load
    try {
        this->remember_(name, report);
    } catch (const utils::exception::IException& e) {
        report.items.push_back({"record", xscene::apply::ItemStatus::Failed, "\"close\" will not know what was opened: " + xscene::system::error_text(e)});
    }
    return report;
}

_nodiscard std::vector<xscene::apply::Target> xscene::manage::Manager::others(const std::string& name) const
{
    const xscene::settings::Settings settings = this->settings();
    xscene::scene::Scene scene = this->_store.load(name);

    if (this->_trust.approved(name, this->_store.content(name))) scene = xscene::scene::load_file(this->_trust.file(name));
    if (!scene.closeOthers) return {};

    std::vector<std::string> keep = settings.keep;
    keep.insert(keep.end(), scene.keep.begin(), scene.keep.end());
    for (const xscene::scene::App& app: scene.apps) {
        const xscene::app::AppPlan plan = xscene::app::plan_app(app, this->_catalog, this->_context.launcher, this->_options.home);
        keep.insert(keep.end(), plan.names.begin(), plan.names.end());
        keep.push_back(app.id);
    }
    return this->closer().others(keep);
}

_nodiscard xscene::apply::Record xscene::manage::Manager::opened(const std::string& name) const
{
    xscene::apply::Record record = this->_records.load(name);

    // After a restart the identifiers are other things
    if (record.boot != this->_context.processes.boot()) return {};
    record.targets = this->closer().remaining(record.targets);
    return record;
}

_nodiscard xscene::apply::Closer xscene::manage::Manager::closer(void) const
{
    const xscene::settings::Settings settings = this->settings();
    std::vector<long long> hosts;

    // Inside tmux the terminal is not an ancestor of the application: ask tmux which one shows it
    if (this->_context.environment("TMUX").has_value() && this->_context.launcher.find("tmux").has_value()) {
        const xscene::system::RunResult result = this->_context.launcher.run({{"tmux", "display-message", "-p", "#{client_pid}"}, "", {}});
        long long pid = 0;
        if (result.ok() && std::from_chars(result.output.data(), result.output.data() + result.output.size(), pid).ec == std::errc{}) hosts.push_back(pid);
    }
    return {{this->_context.desktop, this->_context.processes, this->_context.sleep}, {settings.protect, hosts, std::chrono::seconds(settings.closeTimeout)}};
}

_nodiscard std::vector<xscene::apply::Target> xscene::manage::Manager::loginTargets(void) const
{
    std::vector<std::string> names;

    // An application is known by its id, and by the names its windows and programs take
    for (const std::string& id: this->settings().loginClose) {
        xscene::scene::App app;
        app.id = id;
        const xscene::app::AppPlan plan = xscene::app::plan_app(app, this->_catalog, this->_context.launcher, this->_options.home);
        names.insert(names.end(), plan.names.begin(), plan.names.end());
        names.push_back(id);
    }
    if (names.empty()) return {};
    return this->closer().named(names);
}

void xscene::manage::Manager::armLogin(void) const
{
    std::error_code ignored;

    (void)std::filesystem::remove(this->_options.state / "login.cancel", ignored);
}

_nodiscard bool xscene::manage::Manager::loginCancelled(void) const
{
    std::error_code ignored;

    return std::filesystem::remove(this->_options.state / "login.cancel", ignored);
}

_nodiscard bool xscene::manage::Manager::waitLogin(const std::function<void(const int)>& tick)
{
    this->armLogin();
    for (int left = this->settings().loginDelay; left > 0; --left) {
        if (tick) tick(left);
        this->_context.sleep(std::chrono::seconds(1));
        if (this->loginCancelled()) return false;
    }
    return true;
}

void xscene::manage::Manager::cancelLogin(void) const
{
    x::app::make_private_folder(this->_options.state);
    x::app::write_file(this->_options.state / "login.cancel", "");
}

bool xscene::manage::Manager::saveSession(void)
{
    if (!this->_context.desktop.available()) return false;
    const xscene::scene::Scene scene = xscene::apply::take_snapshot({this->_context.desktop, this->_context.processes, this->_catalog, this->_options.home}, "auto");
    return this->_session.save(scene, this->_context.processes.boot());
}

_nodiscard xscene::apply::LoadReport xscene::manage::Manager::restore(const bool dryRun, xscene::apply::Progress progress)
{
    const std::optional<xscene::scene::Scene> scene = this->previousSession();

    // Written by the application in its private folder: nothing to approve
    if (!scene.has_value()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "nothing to restore");
    return this->run_(*scene, dryRun, std::move(progress));
}

void xscene::manage::Manager::setAutoSnapshot(const bool enabled) const
{
    xscene::settings::Settings settings = this->settings();

    settings.autoSnapshot = enabled;
    x::app::make_private_folder(this->_options.config);
    xscene::settings::save_settings(this->_options.config / "settings.toml", settings);
}

_nodiscard xscene::scene::Scene xscene::manage::Manager::snapshot(const std::string& name, const bool overwrite, const bool dryRun)
{
    x::app::check_name(name);
    const bool exists = this->_store.contains(name);

    if (exists && !overwrite && !dryRun) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a scene named '" + name + "' exists already");
    xscene::scene::Scene scene = xscene::apply::take_snapshot({this->_context.desktop, this->_context.processes, this->_catalog, this->_options.home}, name);
    // Only an approved scene gives its macros: the snapshot is approved, they would be without being read
    if (exists && this->_trust.approved(name, this->_store.content(name))) {
        xscene::scene::Scene previous = this->_store.load(name);
        scene.description = std::move(previous.description);
        scene.closeOthers = previous.closeOthers;
        scene.keep = std::move(previous.keep);
        scene.macros = std::move(previous.macros);
    }
    if (dryRun) return scene;
    this->_store.save(name, scene);
    this->_trust.approve(name, this->_store.content(name));
    return scene;
}

void xscene::manage::Manager::addChecks(x::app::Doctor& doctor) const
{
    doctor.add("windows", [this](void) {
        if (this->_context.desktop.available()) return x::app::CheckResult{x::app::Health::Ok, this->_context.desktop.name(), ""};
        const char* hint = this->_options.compositor == x::desktop::Compositor::Gnome
            ? "gnome-extensions enable xscene@tsukini22.github.io (log out and in after the install)"
            : "scenes still load, windows are not placed nor moved";
        return x::app::CheckResult{x::app::Health::Warning, this->_context.desktop.error(), hint};
    });
    doctor.add("terminal", [this](void) {
        const std::vector<std::string> preferred = preferred_terminals(this->settings(), this->_context.environment);
        const xscene::terminal::Driver* driver = xscene::terminal::choose_driver(preferred, this->_options.compositor, this->_context.launcher);
        if (driver != nullptr) return x::app::CheckResult{x::app::Health::Ok, std::string(driver->name), ""};
        return x::app::CheckResult{x::app::Health::Failure, "no known terminal found", "install one (ptyxis, gnome-terminal, konsole, kitty...) or set \"terminal\" in the settings"};
    });
    doctor.add("keyboard", [this](void) {
        if (this->_context.keyboard.available()) return x::app::CheckResult{x::app::Health::Ok, "macros can type", ""};
        const char* hint = this->_options.windows ? "" : "access to /dev/uinput is needed, see the manual tests of the macros";
        return x::app::CheckResult{x::app::Health::Warning, this->_context.keyboard.error(), hint};
    });
    doctor.add("tmux", [this](void) {
        if (this->_context.launcher.find("tmux").has_value()) return x::app::CheckResult{x::app::Health::Ok, "found", ""};
        return x::app::CheckResult{x::app::Health::Warning, "not found", "install tmux for tabs, splits and resumed sessions"};
    });
    doctor.add("editor", [this](void) {
        const std::vector<std::string> command = this->editorCommand();
        if (!command.empty()) return x::app::CheckResult{x::app::Health::Ok, command.front(), ""};
        return x::app::CheckResult{x::app::Health::Warning, "none", "set $EDITOR for \"xscene edit\""};
    });
}

xscene::manage::Manager::Manager(xscene::manage::ManagerContext context, xscene::manage::ManagerOptions options)
: _context{std::move(context)}, _options{std::move(options)}, _store{this->_options.config / "scenes"}, _trust{this->_options.state / "approved"},
  _catalog{xscene::app::application_folders(this->_context.environment, this->_options.home)}, _records{this->_options.state / "loaded"}, _session{this->_options.state / "session"}
{}
