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
##  @file Cli.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/ApplyType.hpp"
#include "xscene/core/scene/describe.hpp"
#include "xscene/core/macro/Step.hpp"
#include "xscene/ui/cli/Cli.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/text.hpp>
#include <string_view>
#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

static constexpr std::size_t STATUS_WIDTH = 8;

_nodiscard static std::string report_line(const xscene::apply::ItemReport& item)
{
    std::string line(xscene::apply::status_name(item.status));

    line.resize(STATUS_WIDTH, ' ');
    line += item.label;
    if (!item.detail.empty()) line += ": " + item.detail;
    return line;
}

_nodiscard bool xscene::ui::cli::Cli::confirm_(const std::string& question)
{
    std::string answer;

    if (!this->_streams.interactive) return false;
    this->_streams.out << question << " [y/N] " << std::flush;
    if (!std::getline(this->_streams.in, answer)) return false;
    const std::string wanted = x::app::lower(answer);
    return wanted == "y" || wanted == "yes";
}

_nodiscard bool xscene::ui::cli::Cli::approve_(const xscene::manage::Review& review)
{
    this->_streams.out << (review.changed ? "The scene '" + review.name + "' changed since it was approved:" : "The scene '" + review.name + "' would do:") << '\n';
    for (const std::string& line: review.lines)
        this->_streams.out << "  " << line << '\n';
    if (!this->_streams.interactive) {
        this->_streams.errors << "not approved: run \"xscene trust " << review.name << "\" in a terminal\n";
        return false;
    }
    return this->confirm_("Approve it?");
}

void xscene::ui::cli::Cli::list_targets_(const std::vector<xscene::apply::Target>& targets)
{
    for (const xscene::apply::Target& target: targets)
        this->_streams.out << "  " << xscene::apply::describe_target(target) << '\n';
}

_nodiscard bool xscene::ui::cli::Cli::closing_(const std::vector<xscene::apply::Target>& targets, const std::string& question, const bool agreed)
{
    if (!agreed && !this->confirm_(question)) {
        this->_streams.errors << "left open\n";
        return false;
    }
    xscene::apply::Closer closer = this->_manager.closer();
    this->_streams.out << "Closing " << targets.size() << "..." << std::endl;
    std::vector<xscene::apply::Target> left = closer.close(targets, [this, &targets](const std::size_t open) {
        this->_streams.out << "  " << targets.size() - open << " closed, " << open << " still open" << std::endl;
    });
    if (left.empty()) return true;

    this->_streams.out << "Still open (unsaved work?):\n";
    this->list_targets_(left);
    // No flag forces: only an answer to this question
    if (!this->confirm_("Force them? What is not saved is lost")) return false;
    left = closer.force(left);
    if (!left.empty()) {
        this->_streams.errors << "could not be closed:\n";
        for (const xscene::apply::Target& target: left)
            this->_streams.errors << "  " << xscene::apply::describe_target(target) << '\n';
    }
    return left.empty();
}

void xscene::ui::cli::Cli::close_others_(const xscene::ui::cli::Request& request)
{
    const std::vector<xscene::apply::Target> targets = this->_manager.others(request.targets.front());

    if (targets.empty()) return;
    if (request.common.json || !this->_streams.interactive) {
        this->_streams.errors << targets.size() << " other windows left open: closing them is asked, load the scene in a terminal\n";
        return;
    }
    this->_streams.out << "The scene closes the other applications:\n";
    this->list_targets_(targets);
    (void)this->closing_(targets, "Close them?", false);
}

_nodiscard xscene::apply::Progress xscene::ui::cli::Cli::progress_(const xscene::ui::cli::Request& request)
{
    // Nothing is printed on the output of --json but the report
    if (request.common.json) return {};
    return [this](const xscene::apply::ItemReport& item) {this->_streams.out << report_line(item) << std::endl;};
}

_nodiscard int xscene::ui::cli::Cli::report_(const xscene::ui::cli::Request& request, const xscene::apply::LoadReport& report)
{
    if (request.common.json) {
        x::app::Value json = x::app::Value::object();
        json["ok"] = report.ok();
        json["items"] = x::app::Value::array();
        for (const xscene::apply::ItemReport& item: report.items)
            json["items"].push_back({{"label", item.label}, {"status", xscene::apply::status_name(item.status)}, {"detail", item.detail}});
        this->_streams.out << json.dump() << '\n';
    }
    return report.ok() ? OK : KO;
}

int xscene::ui::cli::Cli::list_(const xscene::ui::cli::Request& request)
{
    const std::vector<std::string> names = this->_manager.names();

    if (request.common.json) {
        x::app::Value json = x::app::Value::object();
        json["scenes"] = names;
        this->_streams.out << json.dump() << '\n';
        return OK;
    }
    for (const std::string& name: names)
        this->_streams.out << name << '\n';
    if (names.empty()) this->_streams.errors << "no scene yet: xscene new <name>\n";
    return OK;
}

int xscene::ui::cli::Cli::show_(const xscene::ui::cli::Request& request)
{
    const xscene::manage::Review review = this->_manager.review(request.targets.front());

    if (request.common.json) {
        x::app::Value json = x::app::Value::object();
        json["name"] = review.name;
        json["approved"] = review.approved;
        json["file"] = this->_manager.file(review.name).string();
        json["lines"] = review.lines;
        this->_streams.out << json.dump() << '\n';
        return OK;
    }
    this->_streams.out << review.name << (review.approved ? "" : " (not approved)") << " - " << this->_manager.file(review.name).string() << '\n';
    for (const std::string& line: review.lines)
        this->_streams.out << "  " << line << '\n';
    return OK;
}

int xscene::ui::cli::Cli::load_(const xscene::ui::cli::Request& request)
{
    const std::string& name = request.targets.front();

    if (!request.dryRun) {
        const xscene::manage::Review review = this->_manager.review(name);
        if (!review.approved) {
            if (request.common.json) {
                this->_streams.errors << "not approved: run \"xscene trust " << name << "\"\n";
                return KO;
            }
            if (!this->approve_(review)) return KO;
            this->_manager.approve(review);
        }
        this->close_others_(request);
    } else if (!request.common.json) {
        for (const xscene::apply::Target& target: this->_manager.others(name))
            this->_streams.out << "would ask to close: " << xscene::apply::describe_target(target) << '\n';
    }
    return this->report_(request, this->_manager.load(name, request.dryRun, this->progress_(request)));
}

int xscene::ui::cli::Cli::remove_(const xscene::ui::cli::Request& request)
{
    const std::string& name = request.targets.front();

    if (!this->_manager.contains(name)) {
        this->_streams.errors << "no such scene: " << name << '\n';
        return KO;
    }
    if (!request.yes && !this->confirm_("Delete the scene '" + name + "'?")) {
        this->_streams.errors << "kept: " << name << '\n';
        return KO;
    }
    this->_manager.remove(name);
    this->_streams.out << "removed: " << name << '\n';
    return OK;
}

int xscene::ui::cli::Cli::import_(const xscene::ui::cli::Request& request)
{
    const xscene::manage::Review review = this->_manager.reviewFile(request.targets.front(), request.name);

    if (!this->approve_(review)) return KO;
    this->_manager.add(review);
    this->_streams.out << "added: " << review.name << '\n';
    return OK;
}

int xscene::ui::cli::Cli::trust_(const xscene::ui::cli::Request& request)
{
    const xscene::manage::Review review = this->_manager.review(request.targets.front());

    if (review.approved) {
        this->_streams.out << "already approved: " << review.name << '\n';
        return OK;
    }
    if (!this->approve_(review)) return KO;
    this->_manager.approve(review);
    this->_streams.out << "approved: " << review.name << '\n';
    return OK;
}

int xscene::ui::cli::Cli::snapshot_(const xscene::ui::cli::Request& request)
{
    const std::string& name = request.targets.front();
    bool overwrite = request.yes;

    if (!request.dryRun && !overwrite && this->_manager.contains(name)) {
        if (request.common.json || !this->confirm_("Replace the scene '" + name + "'?")) {
            this->_streams.errors << "kept: " << name << " (--yes replaces it)\n";
            return KO;
        }
        overwrite = true;
    }
    const std::vector<std::string> lines = xscene::scene::describe_scene(this->_manager.snapshot(name, overwrite, request.dryRun));

    if (request.common.json) {
        x::app::Value json = x::app::Value::object();
        json["name"] = name;
        json["saved"] = !request.dryRun;
        json["lines"] = lines;
        this->_streams.out << json.dump() << '\n';
        return OK;
    }
    for (const std::string& line: lines)
        this->_streams.out << "  " << line << '\n';
    if (!request.dryRun) this->_streams.out << "saved: " << this->_manager.file(name).string() << '\n';
    return OK;
}

int xscene::ui::cli::Cli::close_(const xscene::ui::cli::Request& request)
{
    const std::string& name = request.targets.front();

    if (!this->_manager.contains(name)) {
        this->_streams.errors << "no such scene: " << name << '\n';
        return KO;
    }
    const xscene::apply::Record record = this->_manager.opened(name);
    if (record.targets.empty()) this->_streams.out << "nothing of '" << name << "' to close\n";
    else {
        this->list_targets_(record.targets);
        if (request.dryRun) return OK;
        if (!this->closing_(record.targets, "Close what '" + name + "' opened?", request.yes)) return KO;
        this->_streams.out << "closed\n";
    }
    // The sessions of tmux keep what runs in them
    for (const std::string& session: record.sessions)
        this->_streams.out << "tmux session kept: " << session << '\n';
    return OK;
}

int xscene::ui::cli::Cli::restore_(const xscene::ui::cli::Request& request)
{
    const std::optional<xscene::scene::Scene> previous = this->_manager.previousSession();

    if (!previous.has_value()) {
        this->_streams.out << "nothing to restore\n";
        return OK;
    }
    if (!request.dryRun && !request.yes) {
        for (const std::string& line: xscene::scene::describe_scene(*previous))
            this->_streams.out << "  " << line << '\n';
        if (!this->confirm_("Open them again?")) {
            this->_streams.errors << "not restored (--yes does not ask)\n";
            return KO;
        }
    }
    const xscene::apply::LoadReport report = this->_manager.restore(request.dryRun, this->progress_(request));
    // Offered again as long as it was not fully done
    if (!request.dryRun && report.ok()) this->_manager.forgetSession();
    return this->report_(request, report);
}

int xscene::ui::cli::Cli::startup_list_(const xscene::ui::cli::Request& request)
{
    const std::vector<xscene::startup::Entry> entries = this->_manager.startup().list();

    if (request.common.json) {
        x::app::Value json = x::app::Value::object();
        json["entries"] = x::app::Value::array();
        for (const xscene::startup::Entry& entry: entries) {
            json["entries"].push_back({{"id", entry.id}, {"name", entry.name}, {"command", entry.command},
                {"enabled", entry.enabled}, {"system", entry.system}, {"disabledHere", entry.disabledHere}});
        }
        this->_streams.out << json.dump() << '\n';
        return OK;
    }
    for (const xscene::startup::Entry& entry: entries) {
        this->_streams.out << (entry.enabled ? "on   " : "off  ") << xscene::scene::printable(entry.id) << "  " << xscene::scene::printable(entry.name);
        if (entry.disabledHere) this->_streams.out << " (disabled by xscene)";
        this->_streams.out << '\n';
    }
    if (entries.empty()) this->_streams.out << "nothing starts with the session\n";
    return OK;
}

int xscene::ui::cli::Cli::startup_(const xscene::ui::cli::Request& request)
{
    const std::string action = request.targets.empty() ? "list" : request.targets.front();
    const bool named = action == "disable" || action == "enable";

    if ((!named && action != "list" && action != "restore") || (named ? request.targets.size() != 2 : request.targets.size() > 1))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xscene startup [list|disable <name>|enable <name>|restore]");
    if (action == "list") return this->startup_list_(request);
    if (action == "disable") {
        const bool done = this->_manager.startup().disable(request.targets.back());
        this->_streams.out << (done ? "disabled: " : "disabled already: ") << request.targets.back() << '\n';
        return OK;
    }
    if (action == "enable") {
        this->_manager.startup().enable(request.targets.back());
        this->_streams.out << "put back: " << request.targets.back() << '\n';
        return OK;
    }

    const std::vector<xscene::startup::Change> changes = this->_manager.startup().restore();
    int code = OK;
    for (const xscene::startup::Change& change: changes) {
        if (change.done) this->_streams.out << "put back: " << change.id << '\n';
        else {
            this->_streams.errors << change.id << ": " << change.detail << '\n';
            code = KO;
        }
    }
    if (changes.empty()) this->_streams.out << "nothing was disabled by xscene\n";
    return code;
}

// The applications of login.close are asked to close, never forced: nobody may be there to answer
int xscene::ui::cli::Cli::login_(const xscene::ui::cli::Request& request)
{
    if (!request.targets.empty()) {
        if (request.targets.front() != "cancel") throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xscene login [on|off|cancel]");
        this->_manager.cancelLogin();
        this->_streams.out << "cancelled\n";
        return OK;
    }
    const std::vector<std::string> rules = this->_manager.settings().loginClose;
    if (rules.empty()) {
        this->_streams.out << "nothing to close: no application in login.close of the settings\n";
        return OK;
    }
    if (!request.dryRun) {
        std::string listed;
        for (const std::string& rule: rules)
            listed += (listed.empty() ? "" : ", ") + rule;
        this->_streams.out << "closing " << listed << " in " << this->_manager.settings().loginDelay << " s (xscene login cancel, or Ctrl+C)" << std::endl;
        if (!this->_manager.waitLogin()) {
            this->_streams.out << "cancelled\n";
            return OK;
        }
    }

    // Read after the delay: the applications of the session have started by then
    const std::vector<xscene::apply::Target> targets = this->_manager.loginTargets();
    if (targets.empty()) {
        this->_streams.out << "none of them is running\n";
        return OK;
    }
    this->list_targets_(targets);
    if (request.dryRun) return OK;
    xscene::apply::Closer closer = this->_manager.closer();
    const std::vector<xscene::apply::Target> left = closer.close(targets);
    for (const xscene::apply::Target& target: left)
        this->_streams.errors << "left open: " << xscene::apply::describe_target(target) << '\n';
    return left.empty() ? OK : KO;
}

int xscene::ui::cli::Cli::keep(const std::string& scene, const xscene::scene::Macro& macro)
{
    if (macro.keys.empty()) {
        this->_streams.errors << "nothing was recorded\n";
        return KO;
    }

    const std::vector<xscene::scene::Macro> macros = this->_manager.scene(scene).macros;
    const bool replaces = std::ranges::any_of(macros, [&macro](const xscene::scene::Macro& other) {return other.name == macro.name;});
    this->_streams.out << "Recorded, played " << (macro.after.empty() ? std::string("after everything") : "after " + macro.after) << ":\n";
    for (const std::string& step: macro.keys)
        this->_streams.out << "  " << step << '\n';
    if (!this->confirm_((replaces ? "Replace the macro '" : "Save it as the macro '") + macro.name + (replaces ? "' of '" : "' of the scene '") + scene + "'?")) {
        this->_streams.errors << "not saved\n";
        return KO;
    }
    this->_manager.saveMacro(scene, macro);
    this->_streams.out << "saved: " << this->_manager.file(scene).string() << '\n';
    for (const std::string& step: macro.keys)
        if (step.starts_with("secret:")) this->_streams.out << xscene::macro::secret_hint(step.substr(7), this->_manager.options().windows) << '\n';
    return OK;
}

int xscene::ui::cli::Cli::run(const xscene::ui::cli::Request& request)
{
    if (request.command == "list") return this->list_(request);
    if (request.command == "show") return this->show_(request);
    if (request.command == "load") return this->load_(request);
    if (request.command == "remove") return this->remove_(request);
    if (request.command == "import") return this->import_(request);
    if (request.command == "trust") return this->trust_(request);
    if (request.command == "snapshot") return this->snapshot_(request);
    if (request.command == "close") return this->close_(request);
    if (request.command == "restore") return this->restore_(request);
    if (request.command == "startup") return this->startup_(request);
    if (request.command == "login") return this->login_(request);

    const std::string& name = request.targets.front();
    if (request.command == "new") {
        this->_manager.create(name);
        this->_streams.out << "created: " << this->_manager.file(name).string() << '\n';
        return OK;
    }
    this->_manager.edit(name);
    return OK;
}
