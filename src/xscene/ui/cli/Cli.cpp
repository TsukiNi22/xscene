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
#include "xscene/ui/cli/Cli.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/text.hpp>
#include <string_view>
#include <iostream>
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
    xscene::apply::Progress progress;

    // Nothing is printed on the output of --json but the report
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
    }
    if (!request.common.json) progress = [this](const xscene::apply::ItemReport& item) {this->_streams.out << report_line(item) << std::endl;};
    const xscene::apply::LoadReport report = this->_manager.load(name, request.dryRun, progress);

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

int xscene::ui::cli::Cli::run(const xscene::ui::cli::Request& request)
{
    if (request.command == "list") return this->list_(request);
    if (request.command == "show") return this->show_(request);
    if (request.command == "load") return this->load_(request);
    if (request.command == "remove") return this->remove_(request);
    if (request.command == "import") return this->import_(request);
    if (request.command == "trust") return this->trust_(request);
    if (request.command == "snapshot") return this->snapshot_(request);

    const std::string& name = request.targets.front();
    if (request.command == "new") {
        this->_manager.create(name);
        this->_streams.out << "created: " << this->_manager.file(name).string() << '\n';
        return OK;
    }
    this->_manager.edit(name);
    return OK;
}
