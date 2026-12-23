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
##  @file Tty.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/ApplyType.hpp"
#include "xscene/core/scene/describe.hpp"
#include "xscene/core/system/errors.hpp"
#include "xscene/ui/tty/Tty.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/tui/Loop.hpp>
#include <algorithm>
#include <exception>
#include <optional>
#include <utility>
#include <string>
#include <vector>
#include <array>

static constexpr int LIST_WIDTH = 34; // columns of the list, a third of a narrow terminal

void xscene::ui::tty::Tty::say_(const std::string& status, const x::term::Tone tone)
{
    const std::lock_guard lock(this->_lock);

    this->_status = status;
    this->_tone = tone;
}

void xscene::ui::tty::Tty::select_(void)
{
    const std::string name = this->chosen_();
    std::vector<std::string> details;
    std::string title = name;

    try {
        if (!name.empty()) {
            const xscene::manage::Review review = this->_manager.review(name);
            details = review.lines;
            if (!review.approved) title += review.changed ? " (changed)" : " (not approved)";
        }
    } catch (const std::exception& e) {
        // An invalid scene stays listed: it can be edited or removed
        details = {xscene::system::error_text(e)};
        title += " (invalid)";
    }
    const std::lock_guard lock(this->_lock);
    this->_details = details;
    this->_detailsTitle = title;
}

void xscene::ui::tty::Tty::refresh(void)
{
    this->_names = this->_manager.names();
    this->_list.resize(this->_names.size());
    this->select_();
}

void xscene::ui::tty::Tty::work_(const std::string& status, std::function<void(void)> action)
{
    this->wait();
    this->_loading = true;
    this->say_(status, x::term::Tone::Muted);
    this->_loader = std::jthread([this, action = std::move(action)](void) {
        try {
            action();
        } catch (const std::exception& e) {
            this->say_(xscene::system::error_text(e), x::term::Tone::Danger);
        }
        this->_loading = false;
        if (this->_wake) this->_wake();
    });
}

void xscene::ui::tty::Tty::report_(const xscene::apply::ItemReport& item)
{
    {
        const std::lock_guard lock(this->_lock);
        this->_details.push_back(std::string(xscene::apply::status_name(item.status)) + "  " + item.label + (item.detail.empty() ? "" : ": " + item.detail));
    }
    if (this->_wake) this->_wake();
}

_nodiscard std::size_t xscene::ui::tty::Tty::closeNow_(const std::vector<xscene::apply::Target>& targets)
{
    xscene::apply::Closer closer = this->_manager.closer();
    const std::vector<xscene::apply::Target> left = closer.close(targets, [this, &targets](const std::size_t open) {
        this->say_(std::to_string(targets.size() - open) + " closed, " + std::to_string(open) + " still open", x::term::Tone::Muted);
        if (this->_wake) this->_wake();
    });
    const std::lock_guard lock(this->_lock);

    this->_left = left;
    return left.size();
}

void xscene::ui::tty::Tty::forceNow_(const std::vector<xscene::apply::Target>& targets)
{
    xscene::apply::Closer closer = this->_manager.closer();
    const std::vector<xscene::apply::Target> left = closer.force(targets);

    {
        const std::lock_guard lock(this->_lock);
        this->_left.clear(); // asked once, not offered again
    }
    if (left.empty()) this->say_("closed", x::term::Tone::Ok);
    else this->say_(std::to_string(left.size()) + " could not be closed", x::term::Tone::Danger);
}

void xscene::ui::tty::Tty::load_(const std::string& name, const std::vector<xscene::apply::Target>& closing)
{
    {
        const std::lock_guard lock(this->_lock);
        this->_details.clear();
        this->_detailsTitle = "loading " + name;
        this->_left.clear();
    }
    this->work_(closing.empty() ? "loading..." : "closing...", [this, name, closing](void) {
        const std::size_t open = closing.empty() ? 0 : this->closeNow_(closing);
        const xscene::apply::LoadReport report = this->_manager.load(name, false, [this](const xscene::apply::ItemReport& item) {this->report_(item);});
        std::string status = name + (report.ok() ? " loaded" : " loaded with failures");
        if (open > 0) status += ", " + std::to_string(open) + " still open: f forces";
        this->say_(status, report.ok() && open == 0 ? x::term::Tone::Ok : x::term::Tone::Warn);
    });
}

void xscene::ui::tty::Tty::restore_(void)
{
    {
        const std::lock_guard lock(this->_lock);
        this->_details.clear();
        this->_detailsTitle = "restoring";
    }
    this->work_("restoring...", [this](void) {
        const xscene::apply::LoadReport report = this->_manager.restore(false, [this](const xscene::apply::ItemReport& item) {this->report_(item);});
        // Offered again by "xscene restore" as long as it was not fully done
        if (report.ok()) this->_manager.forgetSession();
        this->say_(report.ok() ? "restored" : "restored with failures", report.ok() ? x::term::Tone::Ok : x::term::Tone::Warn);
    });
}

void xscene::ui::tty::Tty::offerRestore(void)
{
    try {
        const std::optional<xscene::scene::Scene> previous = this->_manager.previousSession();
        if (!previous.has_value() || this->_manager.sessionDismissed()) return;
        this->_question = Question::Restore;
        this->_dialog = x::term::Dialog::confirm("Open again what was there before the restart?", xscene::scene::describe_scene(*previous));
    } catch (const std::exception& e) {
        this->say_(xscene::system::error_text(e), x::term::Tone::Danger);
    }
}

// The list shown before closing
_nodiscard static std::vector<std::string> listed(const std::vector<xscene::apply::Target>& targets)
{
    std::vector<std::string> lines;

    for (const xscene::apply::Target& target: targets)
        lines.push_back(xscene::apply::describe_target(target));
    return lines;
}

void xscene::ui::tty::Tty::others_(const std::string& name)
{
    this->_closing = this->_manager.others(name);
    if (this->_closing.empty()) {
        this->load_(name);
        return;
    }
    this->_taken = name;
    this->_question = Question::CloseOthers;
    this->_dialog = x::term::Dialog::confirm("Close the other applications? (no: they stay)", listed(this->_closing));
}

void xscene::ui::tty::Tty::close_(void)
{
    const std::string name = this->chosen_();

    if (name.empty()) return;
    this->_closing = this->_manager.opened(name).targets;
    if (this->_closing.empty()) {
        this->say_("nothing of " + name + " to close", x::term::Tone::Muted);
        return;
    }
    this->_question = Question::Close;
    this->_dialog = x::term::Dialog::confirm("Close what " + name + " opened?", listed(this->_closing));
}

void xscene::ui::tty::Tty::snapshot_(const std::string& name, const bool overwrite)
{
    (void)this->_manager.snapshot(name, overwrite, false);
    this->refresh();
    this->say_(name + " saved from what is open", x::term::Tone::Ok);
}

void xscene::ui::tty::Tty::ask_(void)
{
    const std::string name = this->chosen_();

    if (name.empty()) return;
    this->_review = this->_manager.review(name);
    if (this->_review.approved) {
        this->others_(name);
        return;
    }
    this->_question = Question::Approve;
    this->_dialog = x::term::Dialog::confirm((this->_review.changed ? "Changed: approve " : "Approve and load ") + name + "?", this->_review.lines);
}

void xscene::ui::tty::Tty::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;
    const Question question = this->_question;
    const std::string value = this->_dialog->value();
    this->_dialog.reset();
    this->_question = Question::None;
    // A refused closing still loads, a refused restore is not asked again
    if (answer != x::term::Answer::Accepted) {
        if (question == Question::CloseOthers) this->load_(this->_taken);
        if (question == Question::Restore) this->_manager.dismissSession();
        return;
    }

    if (question == Question::Approve) {
        this->_manager.approve(this->_review);
        this->others_(this->_review.name);
    } else if (question == Question::CloseOthers) {
        this->load_(this->_taken, this->_closing);
    } else if (question == Question::Restore) {
        this->restore_();
    } else if (question == Question::Close) {
        this->work_("closing...", [this, targets = this->_closing](void) {
            const std::size_t open = this->closeNow_(targets);
            if (open == 0) this->say_("closed", x::term::Tone::Ok);
            else this->say_(std::to_string(open) + " still open: f forces", x::term::Tone::Warn);
        });
    } else if (question == Question::Force) {
        this->work_("forcing...", [this, targets = this->_closing](void) {this->forceNow_(targets);});
    } else if (question == Question::Remove) {
        const std::string name = this->chosen_();
        this->_manager.remove(name);
        this->refresh();
        this->say_(name + " removed", x::term::Tone::Ok);
    } else if (question == Question::Create && !value.empty()) {
        this->_manager.create(value);
        this->refresh();
        this->_edit = value;
    } else if (question == Question::Snapshot && !value.empty()) {
        if (!this->_manager.contains(value)) {
            this->snapshot_(value, false);
            return;
        }
        this->_taken = value;
        this->_question = Question::Replace;
        this->_dialog = x::term::Dialog::confirm("Replace the scene " + value + "?");
    } else if (question == Question::Replace) {
        this->snapshot_(this->_taken, true);
    }
}

void xscene::ui::tty::Tty::key_(const x::term::Event& event)
{
    const std::size_t selected = this->_list.selected();

    if (x::term::is_key(event, "q") || x::term::is_key(event, "escape") || x::term::is_key(event, "ctrl+c")) {
        if (!this->_loading) this->_done = true;
        return;
    }
    if (this->_list.handle(event)) {
        if (this->_list.selected() != selected && !this->_loading) this->select_();
        return;
    }
    if (this->_loading) return;
    if (x::term::is_key(event, "enter")) this->ask_();
    else if (x::term::is_key(event, "r")) this->refresh();
    else if (x::term::is_key(event, "n")) {
        this->_question = Question::Create;
        this->_dialog = x::term::Dialog::input("Name of the new scene");
    } else if (x::term::is_key(event, "s")) {
        this->_question = Question::Snapshot;
        this->_dialog = x::term::Dialog::input("Save what is open as the scene");
    } else if (x::term::is_key(event, "c")) {
        this->close_();
    } else if (x::term::is_key(event, "f") && !this->_left.empty()) {
        // Only here, after the closing: the second thread is done
        this->_closing = this->_left;
        this->_question = Question::Force;
        this->_dialog = x::term::Dialog::confirm("Force them? What is not saved is lost", listed(this->_closing));
    } else if (x::term::is_key(event, "e")) {
        this->_edit = this->chosen_();
    } else if (x::term::is_key(event, "d") && !this->_names.empty()) {
        this->_question = Question::Remove;
        this->_dialog = x::term::Dialog::confirm("Delete the scene " + this->chosen_() + "?");
    }
}

void xscene::ui::tty::Tty::handle(const x::term::Event& event)
{
    // A failed action is shown, the interface stays
    try {
        if (this->_dialog.has_value()) this->answer_(event);
        else this->key_(event);
    } catch (const std::exception& e) {
        this->say_(xscene::system::error_text(e), x::term::Tone::Danger);
    }
}

std::optional<x::term::Point> xscene::ui::tty::Tty::draw(x::term::Grid& grid)
{
    const x::term::Size size = grid.size();
    const int width = std::min(LIST_WIDTH, std::max(size.cols / 3, 12));
    const int height = std::max(size.rows - 2, 3); // status and hints below
    const std::array<x::term::Hint, 8> hints = {{
        {"enter", "load", {}}, {"c", "close", {}}, {"s", "snapshot", {}}, {"n", "new", {}}, {"e", "edit", {}}, {"d", "delete", {}}, {"r", "refresh", {}}, {"q", "quit", {}},
    }};

    grid.fill({0, 0, size.cols, size.rows}, this->_theme.style());
    const x::term::Rect listed = x::term::draw_frame(grid, {0, 0, width, height}, "Scenes", this->_theme);
    this->_list.draw(grid, listed, [this](const std::size_t i) {return x::term::ListRow{this->_names[i], "", x::term::Tone::Normal};}, this->_theme);
    if (this->_names.empty()) (void)grid.text(listed.x, listed.y, "none: press n", this->_theme.style(x::term::Tone::Muted), listed.w);

    {
        const std::lock_guard lock(this->_lock);
        const x::term::Rect inside = x::term::draw_frame(grid, {width, 0, size.cols - width, height}, this->_detailsTitle, this->_theme);
        // The end of a long load stays visible
        const std::size_t rows = static_cast<std::size_t>(std::max(inside.h, 0));
        const std::size_t first = this->_loading && this->_details.size() > rows ? this->_details.size() - rows : 0;
        for (std::size_t i = first; i < this->_details.size() && i - first < rows; ++i)
            (void)grid.text(inside.x, inside.y + static_cast<int>(i - first), this->_details[i], this->_theme.style(), inside.x + inside.w);
        (void)grid.text(1, size.rows - 2, this->_status, this->_theme.style(this->_tone), size.cols - 1);
    }
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, this->_theme);

    if (this->_dialog.has_value()) return this->_dialog->draw(grid, this->_theme);
    return std::nullopt;
}

void xscene::ui::tty::Tty::run(x::term::ITerminal& terminal, const x::term::Capabilities& capabilities)
{
    this->refresh();
    this->offerRestore();
    while (!this->_done) {
        x::term::Loop loop(terminal, capabilities);
        this->_wake = [&loop](void) {loop.redraw();};
        loop.run([this, &loop](const x::term::Event& event) {
            this->handle(event);
            if (this->_done || !this->_edit.empty()) loop.quit();
        }, [this](x::term::Grid& grid) {return this->draw(grid);});
        // The loading thread holds _wake: ended before the loop goes
        this->wait();
        this->_wake = {};
        if (this->_edit.empty()) return; // quit, or the input closed

        const std::string name = this->_edit;
        this->_edit.clear();
        try {
            this->_manager.edit(name);
            this->say_(name + " saved", x::term::Tone::Ok);
        } catch (const std::exception& e) {
            this->say_(xscene::system::error_text(e), x::term::Tone::Danger);
        }
        this->refresh();
    }
}

xscene::ui::tty::Tty::Tty(xscene::manage::Manager& manager, const x::term::Theme& theme)
: _manager{manager}, _theme{theme}
{}
