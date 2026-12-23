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
##  @file Loader.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/system/errors.hpp"
#include "xscene/core/apply/Loader.hpp"
#include "xscene/core/app/resolve.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <map>
#include <set>

static constexpr std::chrono::milliseconds STEP{100}; // between two looks at the windows
static constexpr std::chrono::milliseconds SETTLE{2000}; // before an existing window is taken again

xscene::apply::Loader::Loader(xscene::apply::LoaderContext context, xscene::apply::LoaderOptions options)
: _context{std::move(context)}, _options{std::move(options)}
{
    /* Nothing */
}

void xscene::apply::Loader::report_(xscene::apply::LoadReport& report, xscene::apply::ItemReport item)
{
    if (this->_progress) this->_progress(item);
    report.items.push_back(std::move(item));
}

std::set<std::uint64_t> xscene::apply::Loader::windows_(void)
{
    std::set<std::uint64_t> ids;

    if (!this->_context.desktop.available()) return ids;
    for (const xscene::system::Window& window: this->_context.desktop.list())
        ids.insert(window.id);
    return ids;
}

std::optional<xscene::system::Window> xscene::apply::Loader::wait_(const xscene::app::WindowCriteria& criteria, const std::set<std::uint64_t>& before)
{
    std::set<std::uint64_t> old = before;
    old.insert(this->_taken.begin(), this->_taken.end());

    for (std::chrono::milliseconds waited{0}; waited <= this->_options.windowTimeout; waited += STEP) {
        const std::vector<xscene::system::Window> windows = this->_context.desktop.list();
        std::optional<xscene::system::Window> found = xscene::app::find_window(windows, criteria, old);
        if (found.has_value()) return found;
        // An application with one instance shows nothing new: take its window back
        if (waited >= SETTLE) {
            found = xscene::app::find_window(windows, criteria, this->_taken);
            if (found.has_value()) return found;
        }
        this->_context.sleep(STEP);
    }
    return std::nullopt;
}

std::string xscene::apply::Loader::place_(const std::uint64_t window, const xscene::scene::Placement& place)
{
    std::string detail;

    if (place.workspace.has_value() && !this->_context.desktop.moveToWorkspace(window, *place.workspace))
        detail = "not moved to the workspace " + std::to_string(*place.workspace);
    if (place.frame.has_value() && !this->_context.desktop.place(window, *place.frame))
        detail += std::string(detail.empty() ? "" : ", ") + "not resized";
    return detail;
}

// Is a macro waiting for this item
static bool awaited(const xscene::scene::Scene& scene, const std::string& after)
{
    return std::ranges::any_of(scene.macros, [&after](const xscene::scene::Macro& macro) {return macro.after == after;});
}

static std::string join(const std::vector<std::string>& parts)
{
    std::string text;

    for (const std::string& part: parts)
        text += (text.empty() ? "" : ", ") + part;
    return text;
}

void xscene::apply::Loader::terminal_(const xscene::scene::Scene& scene, const std::size_t index, const bool dryRun, xscene::apply::LoadReport& report)
{
    const xscene::scene::Terminal& terminal = scene.terminals[index];
    const std::string label = "terminal " + std::to_string(index + 1);
    const xscene::terminal::TerminalPlan plan = this->_context.opener.plan(scene, index);
    std::vector<std::string> notes = plan.notes;

    if (!plan.error.empty()) return this->report_(report, {label, xscene::apply::ItemStatus::Failed, plan.error});
    if (dryRun) {
        if (!plan.session.empty()) notes.insert(notes.begin(), "tmux session " + plan.session);
        notes.insert(notes.begin(), plan.windows.front().app);
        return this->report_(report, {label, xscene::apply::ItemStatus::Planned, join(notes)});
    }

    const std::set<std::uint64_t> before = this->windows_();
    const xscene::terminal::OpenResult result = this->_context.opener.open(terminal, plan);
    if (!result.opened) return this->report_(report, {label, xscene::apply::ItemStatus::Skipped, "the session " + plan.session + " is already open"});

    xscene::apply::Opened opened{label, result.pids, {}, plan.session};
    const bool needed = !terminal.place.empty() || awaited(scene, "terminal:" + std::to_string(index + 1));
    if (!terminal.place.empty() && !this->_context.desktop.available()) notes.emplace_back("not placed: " + this->_context.desktop.error());
    for (std::size_t i = 0; needed && this->_context.desktop.available() && i < plan.windows.size(); ++i) {
        const std::optional<xscene::system::Window> window = this->wait_({{plan.windows[i].app}, {result.pids[i]}, plan.windows[i].title}, before);
        if (!window.has_value()) {notes.emplace_back("its window was not found"); continue;}
        this->_taken.insert(window->id);
        opened.windows.push_back(window->id);
        const std::string failure = this->place_(window->id, terminal.place);
        if (!failure.empty()) notes.push_back(failure);
    }
    for (std::size_t i = 0; !needed && this->_context.desktop.available() && i < plan.windows.size(); ++i)
        this->_pending.push_back({report.opened.size(), {{plan.windows[i].app}, {result.pids[i]}, plan.windows[i].title}, before});
    if (!opened.windows.empty()) this->_items.insert_or_assign("terminal:" + std::to_string(index + 1), opened.windows.front());
    report.opened.push_back(std::move(opened));
    this->report_(report, {label, xscene::apply::ItemStatus::Done, join(notes)});
}

void xscene::apply::Loader::app_(const xscene::scene::App& app, const bool needWindow, const bool dryRun, xscene::apply::LoadReport& report)
{
    const std::string label = "app " + app.id;
    const xscene::app::AppPlan plan = xscene::app::plan_app(app, this->_context.catalog, this->_context.launcher, this->_options.home);
    const bool desktop = this->_context.desktop.available();

    if (!plan.error.empty()) return this->report_(report, {label, xscene::apply::ItemStatus::Failed, plan.error});
    if (dryRun) return this->report_(report, {label, xscene::apply::ItemStatus::Planned, join(plan.launches.front().argv)});

    // Nothing to open in it and already there: only its place is applied
    if (desktop && app.urls.empty() && app.files.empty() && app.args.empty()) {
        const std::optional<xscene::system::Window> window = xscene::app::find_window(this->_context.desktop.list(), {plan.names, {}, ""}, this->_taken);
        if (window.has_value()) {
            this->_taken.insert(window->id);
            this->_items.insert_or_assign("app:" + app.id, window->id);
            const std::string failure = this->place_(window->id, app.place);
            return this->report_(report, {label, xscene::apply::ItemStatus::Skipped, failure.empty() ? "already open" : "already open, " + failure});
        }
    }

    const std::set<std::uint64_t> before = this->windows_();
    xscene::apply::Opened opened{label, {}, {}, ""};
    std::string detail;
    for (const xscene::system::Launch& launch: plan.launches)
        opened.pids.push_back(this->_context.launcher.start(launch));

    if (!app.place.empty() && !desktop) detail = "not placed: " + this->_context.desktop.error();
    if (desktop && (needWindow || !app.place.empty())) {
        const std::optional<xscene::system::Window> window = this->wait_({plan.names, opened.pids, ""}, before);
        if (window.has_value()) {
            this->_taken.insert(window->id);
            this->_items.insert_or_assign("app:" + app.id, window->id);
            // A window already there before the load is not one to close with the scene
            if (!before.contains(window->id)) opened.windows.push_back(window->id);
            detail = this->place_(window->id, app.place);
        } else {
            detail = "its window was not found";
        }
    } else if (desktop) {
        this->_pending.push_back({report.opened.size(), {plan.names, opened.pids, ""}, before});
    }
    report.opened.push_back(std::move(opened));
    this->report_(report, {label, xscene::apply::ItemStatus::Done, detail});
}

// Only new windows: what was already open is not closed with the scene
void xscene::apply::Loader::collect_(xscene::apply::LoadReport& report)
{
    for (std::chrono::milliseconds waited{0}; !this->_pending.empty() && waited <= SETTLE; waited += STEP) {
        const std::vector<xscene::system::Window> windows = this->_context.desktop.list();
        std::erase_if(this->_pending, [this, &report, &windows](const xscene::apply::PendingWindow& pending) {
            std::set<std::uint64_t> old = pending.before;
            old.insert(this->_taken.begin(), this->_taken.end());
            const std::optional<xscene::system::Window> window = xscene::app::find_window(windows, pending.criteria, old);
            if (!window.has_value()) return false;
            this->_taken.insert(window->id);
            report.opened[pending.opened].windows.push_back(window->id);
            return true;
        });
        if (!this->_pending.empty()) this->_context.sleep(STEP);
    }
}

void xscene::apply::Loader::after_(const xscene::scene::Scene& scene, const std::string& after, const bool dryRun, xscene::apply::LoadReport& report)
{
    for (const xscene::scene::Macro& macro: scene.macros) {
        if (macro.after != after) continue;
        const std::string label = "macro " + (macro.name.empty() ? "of " + after : macro.name);
        if (dryRun) this->report_(report, {label, xscene::apply::ItemStatus::Planned, join(macro.keys)});
        else if (!this->_macros) this->report_(report, {label, xscene::apply::ItemStatus::Skipped, "macros cannot be run here"});
        else {
            const auto item = this->_items.find(after);
            this->report_(report, this->_macros(macro, item == this->_items.end() ? std::nullopt : std::optional<std::uint64_t>(item->second)));
        }
    }
}

xscene::apply::LoadReport xscene::apply::Loader::load(const xscene::scene::Scene& scene, const bool dryRun)
{
    xscene::apply::LoadReport report;
    std::vector<std::string> done = {""};

    this->_taken.clear();
    this->_items.clear();
    this->_pending.clear();
    for (std::size_t i = 0; i < scene.terminals.size(); ++i) {
        const std::string after = "terminal:" + std::to_string(i + 1);
        try {
            this->terminal_(scene, i, dryRun, report);
        } catch (const utils::exception::IException& e) {
            this->report_(report, {"terminal " + std::to_string(i + 1), xscene::apply::ItemStatus::Failed, xscene::system::error_text(e)});
        }
        this->after_(scene, after, dryRun, report);
        done.push_back(after);
    }
    for (const xscene::scene::App& app: scene.apps) {
        const std::string after = "app:" + app.id;
        try {
            this->app_(app, awaited(scene, after), dryRun, report);
        } catch (const utils::exception::IException& e) {
            this->report_(report, {"app " + app.id, xscene::apply::ItemStatus::Failed, xscene::system::error_text(e)});
        }
        this->after_(scene, after, dryRun, report);
        done.push_back(after);
    }
    this->after_(scene, "", dryRun, report);
    this->collect_(report);

    for (const xscene::scene::Macro& macro: scene.macros)
        if (std::ranges::find(done, macro.after) == done.end())
            this->report_(report, {"macro " + macro.name, xscene::apply::ItemStatus::Failed, "nothing is called '" + macro.after + "'"});
    return report;
}
