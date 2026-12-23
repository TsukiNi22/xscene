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
##  @file Record.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xscene/core/apply/Record.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/service/Service.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// Once: the same window of two loads is one target
static void add(xscene::apply::Record& record, const xscene::apply::Target& target)
{
    if (std::ranges::find(record.targets, target) == record.targets.end()) record.targets.push_back(target);
}

void xscene::apply::record_opened(xscene::apply::Record& record, const xscene::apply::LoadReport& report, const std::vector<xscene::system::Window>& windows, const std::vector<xscene::system::Process>& processes)
{
    for (const xscene::apply::Opened& opened: report.opened) {
        for (const std::uint64_t id: opened.windows) {
            const auto window = std::ranges::find_if(windows, [id](const xscene::system::Window& one) {return one.id == id;});
            if (window != windows.end()) add(record, {window->id, window->pid, window->app, window->title});
        }
        for (std::size_t i = 0; opened.windows.empty() && i < opened.pids.size(); ++i) {
            const auto process = std::ranges::find_if(processes, [&opened, i](const xscene::system::Process& one) {return one.pid == opened.pids[i];});
            if (process != processes.end()) add(record, {0, process->pid, process->name, ""});
        }
        if (!opened.session.empty() && std::ranges::find(record.sessions, opened.session) == record.sessions.end()) record.sessions.push_back(opened.session);
    }
}

_nodiscard std::filesystem::path xscene::apply::RecordStore::file_(const std::string& name) const
{
    x::app::check_name(name);
    return this->_folder / (name + ".json");
}

_nodiscard xscene::apply::Record xscene::apply::RecordStore::load(const std::string& name) const
{
    x::app::Document document(this->file_(name), x::app::Format::Json);
    xscene::apply::Record record;

    if (!document.load()) return record;
    record.boot = document.get("boot", "");
    record.sessions = document.get("sessions", std::vector<std::string>{});
    for (const x::app::Value& value: document.values().value("targets", x::app::Value::array())) {
        record.targets.push_back({
            value.value("window", std::uint64_t{0}), value.value("pid", 0LL),
            value.value("app", std::string()), value.value("title", std::string()),
        });
    }
    return record;
}

void xscene::apply::RecordStore::save(const std::string& name, const xscene::apply::Record& record) const
{
    x::app::make_private_folder(this->_folder);
    x::app::Document document(this->file_(name), x::app::Format::Json);
    x::app::Value targets = x::app::Value::array();

    for (const xscene::apply::Target& target: record.targets)
        targets.push_back({{"window", target.window}, {"pid", target.pid}, {"app", target.app}, {"title", target.title}});
    document.set("boot", record.boot);
    document.set("sessions", record.sessions);
    document.set("targets", targets);
    document.save();
}

void xscene::apply::RecordStore::remove(const std::string& name) const
{
    std::error_code error;

    (void)std::filesystem::remove(this->file_(name), error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "cannot remove the record of '" + name + "': " + error.message());
}
