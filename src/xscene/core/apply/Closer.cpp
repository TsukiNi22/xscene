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
##  @file Closer.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/Closer.hpp"
#include "xscene/core/app/matcher.hpp"
#include <algorithm>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <set>

static constexpr std::chrono::milliseconds STEP{250}; // between two looks at what is open
static constexpr std::chrono::milliseconds KILLED{2000}; // given to a killed process to go

// Still the same window, or the same program: identifiers are reused
static bool present(const xscene::apply::Target& target, const std::vector<xscene::system::Window>& windows, const std::vector<xscene::system::Process>& processes)
{
    if (target.window != 0)
        return std::ranges::any_of(windows, [&target](const xscene::system::Window& window) {return window.id == target.window && window.app == target.app;});
    return std::ranges::any_of(processes, [&target](const xscene::system::Process& process) {return process.pid == target.pid && process.name == target.app;});
}

_nodiscard std::string xscene::apply::describe_target(const xscene::apply::Target& target)
{
    const std::string app = target.app.empty() ? "unknown application" : target.app;
    return target.title.empty() ? app : app + " - " + target.title;
}

_nodiscard std::vector<xscene::apply::Target> xscene::apply::Closer::allowed_(const std::vector<xscene::apply::Target>& targets) const
{
    const std::vector<xscene::system::Process> processes = this->_context.processes.list();
    const xscene::apply::Protected guard(processes, this->_context.processes.self(), this->_options.protect, this->_options.hosts);
    std::vector<xscene::system::Window> windows;
    std::vector<xscene::apply::Target> allowed;

    if (this->_context.desktop.available()) windows = this->_context.desktop.list();
    for (const xscene::apply::Target& target: targets) {
        if (!present(target, windows, processes)) continue;
        const bool kept = target.window != 0
            ? std::ranges::any_of(windows, [&target, &guard](const xscene::system::Window& window) {return window.id == target.window && guard.window(window);})
            : std::ranges::any_of(processes, [&target, &guard](const xscene::system::Process& process) {return process.pid == target.pid && guard.process(process);});
        if (!kept) allowed.push_back(target);
    }
    return allowed;
}

_nodiscard std::vector<xscene::apply::Target> xscene::apply::Closer::others(const std::vector<std::string>& keep) const
{
    std::vector<xscene::apply::Target> targets;

    if (!this->_context.desktop.available()) return targets;
    for (const xscene::system::Window& window: this->_context.desktop.list())
        if (!xscene::app::same_app(window.app, keep)) targets.push_back({window.id, window.pid, window.app, window.title});
    return this->allowed_(targets);
}

void xscene::apply::Closer::ask(const std::vector<xscene::apply::Target>& targets)
{
    for (const xscene::apply::Target& target: this->allowed_(targets)) {
        if (target.window != 0) (void)this->_context.desktop.close(target.window);
        else (void)this->_context.processes.terminate(target.pid);
    }
}

_nodiscard std::vector<xscene::apply::Target> xscene::apply::Closer::close(const std::vector<xscene::apply::Target>& targets, const xscene::apply::ClosingProgress& progress)
{
    std::vector<xscene::apply::Target> left = this->allowed_(targets);
    std::size_t shown = left.size();

    this->ask(left);
    for (std::chrono::milliseconds waited{0}; !left.empty() && waited < this->_options.timeout; waited += STEP) {
        this->_context.sleep(STEP);
        left = this->allowed_(left);
        if (progress && left.size() != shown) progress(left.size());
        shown = left.size();
    }
    return left;
}

_nodiscard std::vector<xscene::apply::Target> xscene::apply::Closer::force(const std::vector<xscene::apply::Target>& targets)
{
    std::vector<xscene::apply::Target> left = this->allowed_(targets);
    std::set<std::uint64_t> wanted;
    std::set<long long> pids;

    for (const xscene::apply::Target& target: left)
        wanted.insert(target.window);
    std::vector<xscene::system::Window> windows;
    if (this->_context.desktop.available()) windows = this->_context.desktop.list();
    for (const xscene::apply::Target& target: left) {
        // Killing it would also close a window the user did not agree to lose
        const bool shared = std::ranges::any_of(windows, [&target, &wanted](const xscene::system::Window& window) {
            return window.pid == target.pid && !wanted.contains(window.id);
        });
        if (target.pid > 1 && !shared && pids.insert(target.pid).second) (void)this->_context.processes.kill(target.pid);
    }
    for (std::chrono::milliseconds waited{0}; !left.empty() && waited < KILLED; waited += STEP) {
        left = this->allowed_(left);
        if (!left.empty()) this->_context.sleep(STEP);
    }
    return left;
}

xscene::apply::Closer::Closer(xscene::apply::CloserContext context, xscene::apply::CloserOptions options)
: _context{std::move(context)}, _options{std::move(options)}
{
    /* Nothing */
}
