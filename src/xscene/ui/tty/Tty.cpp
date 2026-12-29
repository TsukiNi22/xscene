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
#include "xscene/ui/tty/texts.hpp"
#include "xscene/ui/tty/Tty.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/term/text/unicode.hpp>
#include <x/term/text/layout.hpp>
#include <x/term/tui/Loop.hpp>
#include <string_view>
#include <algorithm>
#include <exception>
#include <optional>
#include <utility>
#include <variant>
#include <cstddef>
#include <cctype>
#include <string>
#include <vector>

static constexpr int LIST_WIDTH = 34; // columns of the list, a third of a narrow terminal
static constexpr std::size_t STATUS_ROWS = 3; // at most, an error may be long
static constexpr std::size_t WHEEL = 3; // lines of one turn

_nodiscard static std::string lower(std::string text)
{
    std::ranges::transform(text, text.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
    return text;
}

// Nothing of a line is changed or lost: a command is shown as it runs. The rest goes under its indentation
static void wrap_into(std::string_view line, const int width, std::vector<std::string>& into)
{
    const std::size_t indent = std::min({line.find_first_not_of(' '), line.size(), static_cast<std::size_t>(std::max(width / 2, 0))});
    std::string prefix;
    std::size_t start = 0;

    do {
        const int room = std::max(width - static_cast<int>(prefix.size()), 2);
        const std::size_t first = start == 0 ? indent : start; // no cut inside the indentation
        std::size_t pos = start;
        std::size_t space = 0;
        int used = 0;
        while (pos < line.size()) {
            std::size_t next = pos;
            const char32_t c = x::term::decode_utf8(line, next);
            used += x::term::char_width(c);
            if (used > room) break;
            pos = next;
            if (c == U' ') space = pos;
        }
        if (pos == start) pos = line.size(); // never stuck
        else if (pos < line.size() && space > first) pos = space;
        into.push_back(prefix + std::string(line.substr(start, pos - start)));
        prefix.assign(indent + 2, ' ');
        start = pos;
    } while (start < line.size());
}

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
            if (!review.approved) title = this->_texts.get(review.changed ? "tty.changed" : "tty.unapproved", {{"name", name}});
        }
    } catch (const std::exception& e) {
        // An invalid scene stays listed: it can be edited or removed
        details = {xscene::system::error_text(e)};
        title = this->_texts.get("tty.invalid", {{"name", name}});
    }
    const std::lock_guard lock(this->_lock);
    this->_details = details;
    this->_detailsTitle = title;
    this->_scroll = 0;
    this->_follow = false;
}

void xscene::ui::tty::Tty::filter_(void)
{
    const std::string chosen = this->chosen_();
    const std::string wanted = lower(this->_filter.text());

    this->_names.clear();
    for (const std::string& name: this->_all) {
        if (lower(name).find(wanted) != std::string::npos) this->_names.push_back(name);
    }
    this->_list.resize(this->_names.size());
    const auto found = std::ranges::find(this->_names, chosen);
    if (found != this->_names.end()) this->_list.select(static_cast<std::size_t>(found - this->_names.begin()));
    this->select_();
}

void xscene::ui::tty::Tty::reveal_(const std::string& name)
{
    this->_filter.set("");
    this->refresh();
    const auto found = std::ranges::find(this->_names, name);
    if (found == this->_names.end()) return;
    this->_list.select(static_cast<std::size_t>(found - this->_names.begin()));
    this->select_();
}

void xscene::ui::tty::Tty::refresh(void)
{
    this->_all = this->_manager.names();
    this->filter_();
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
        this->_details.push_back(this->_texts.get("status." + std::string(xscene::apply::status_name(item.status))) + "  " + item.label + (item.detail.empty() ? "" : ": " + item.detail));
    }
    if (this->_wake) this->_wake();
}

_nodiscard std::size_t xscene::ui::tty::Tty::closeNow_(const std::vector<xscene::apply::Target>& targets)
{
    xscene::apply::Closer closer = this->_manager.closer();
    const std::vector<xscene::apply::Target> left = closer.close(targets, [this, &targets](const std::size_t open) {
        this->say_(this->_texts.get("tty.progress", {{"closed", std::to_string(targets.size() - open)}, {"open", std::to_string(open)}}), x::term::Tone::Muted);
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
    if (left.empty()) this->say_(this->_texts.get("tty.closed"), x::term::Tone::Ok);
    else this->say_(this->_texts.get("tty.stuck", {{"count", std::to_string(left.size())}}), x::term::Tone::Danger);
}

void xscene::ui::tty::Tty::load_(const std::string& name, const std::vector<xscene::apply::Target>& closing)
{
    {
        const std::lock_guard lock(this->_lock);
        this->_details.clear();
        this->_detailsTitle = this->_texts.get("tty.loading", {{"name", name}});
        this->_left.clear();
        this->_follow = true;
    }
    this->work_(this->_texts.get(closing.empty() ? "tty.loading.status" : "tty.closing"), [this, name, closing](void) {
        const std::size_t open = closing.empty() ? 0 : this->closeNow_(closing);
        const xscene::apply::LoadReport report = this->_manager.load(name, false, [this](const xscene::apply::ItemReport& item) {this->report_(item);});
        std::string status = this->_texts.get(report.ok() ? "tty.loaded" : "tty.loaded.failures", {{"name", name}});
        if (open > 0) status += ", " + this->_texts.get("tty.still", {{"count", std::to_string(open)}});
        this->say_(status, report.ok() && open == 0 ? x::term::Tone::Ok : x::term::Tone::Warn);
    });
}

void xscene::ui::tty::Tty::restore_(void)
{
    {
        const std::lock_guard lock(this->_lock);
        this->_details.clear();
        this->_detailsTitle = this->_texts.get("tty.restoring.title");
        this->_follow = true;
    }
    this->work_(this->_texts.get("tty.restoring"), [this](void) {
        const xscene::apply::LoadReport report = this->_manager.restore(false, [this](const xscene::apply::ItemReport& item) {this->report_(item);});
        // Offered again by "xscene restore" as long as it was not fully done
        if (report.ok()) this->_manager.forgetSession();
        this->say_(this->_texts.get(report.ok() ? "tty.restored" : "tty.restored.failures"), report.ok() ? x::term::Tone::Ok : x::term::Tone::Warn);
    });
}

void xscene::ui::tty::Tty::offerRestore(void)
{
    try {
        const std::optional<xscene::scene::Scene> previous = this->_manager.previousSession();
        if (!previous.has_value() || this->_manager.sessionDismissed()) return;
        this->_question = Question::Restore;
        this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.restore"), xscene::scene::describe_scene(*previous, this->_texts.language()));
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
    this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.others"), listed(this->_closing));
}

void xscene::ui::tty::Tty::close_(void)
{
    const std::string name = this->chosen_();

    if (name.empty()) return;
    this->_closing = this->_manager.opened(name).targets;
    if (this->_closing.empty()) {
        this->say_(this->_texts.get("tty.nothing", {{"name", name}}), x::term::Tone::Muted);
        return;
    }
    this->_question = Question::Close;
    this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.close", {{"name", name}}), listed(this->_closing));
}

void xscene::ui::tty::Tty::snapshot_(const std::string& name, const bool overwrite)
{
    (void)this->_manager.snapshot(name, overwrite, false);
    this->reveal_(name);
    this->say_(this->_texts.get("tty.saved", {{"name", name}}), x::term::Tone::Ok);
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
    this->_dialog = x::term::Dialog::confirm(this->_texts.get(this->_review.changed ? "tty.ask.changed" : "tty.ask.approve", {{"name", name}}), this->_review.lines);
}

void xscene::ui::tty::Tty::answer_(const x::term::Event& event)
{
    x::term::Answer answer = this->_dialog->handle(event);

    // The help closes as it opened
    if (this->_question == Question::Help && (x::term::is_key(event, "?") || x::term::is_key(event, "q"))) answer = x::term::Answer::Cancelled;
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
        this->work_(this->_texts.get("tty.closing"), [this, targets = this->_closing](void) {
            const std::size_t open = this->closeNow_(targets);
            if (open == 0) this->say_(this->_texts.get("tty.closed"), x::term::Tone::Ok);
            else this->say_(this->_texts.get("tty.still", {{"count", std::to_string(open)}}), x::term::Tone::Warn);
        });
    } else if (question == Question::Force) {
        this->work_(this->_texts.get("tty.forcing"), [this, targets = this->_closing](void) {this->forceNow_(targets);});
    } else if (question == Question::Remove) {
        const std::string name = this->chosen_();
        this->_manager.remove(name);
        this->refresh();
        this->say_(this->_texts.get("tty.removed", {{"name", name}}), x::term::Tone::Ok);
    } else if (question == Question::Create && !value.empty()) {
        this->_manager.create(value);
        this->reveal_(value);
        this->_edit = value;
    } else if (question == Question::Snapshot && !value.empty()) {
        if (!this->_manager.contains(value)) {
            this->snapshot_(value, false);
            return;
        }
        this->_taken = value;
        this->_question = Question::Replace;
        this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.replace", {{"name", value}}));
    } else if (question == Question::Replace) {
        this->snapshot_(this->_taken, true);
    }
}

void xscene::ui::tty::Tty::quit_(void)
{
    if (!this->_loading) this->_done = true;
    else this->say_(this->_texts.get("tty.busy"), x::term::Tone::Warn);
}

void xscene::ui::tty::Tty::help_(void)
{
    std::vector<std::string> lines;

    for (const char* key: {"load", "close", "snapshot", "new", "edit", "delete", "filter", "scroll", "force", "refresh", "quit"})
        lines.push_back(this->_texts.get(std::string("tty.key.") + key));
    this->_question = Question::Help;
    this->_dialog = x::term::Dialog::text(this->_texts.get("tty.help"), lines);
}

bool xscene::ui::tty::Tty::typing_(const x::term::Event& event)
{
    // The moves stay those of the list
    if (x::term::is_key(event, "up") || x::term::is_key(event, "down")) return false;
    if (x::term::is_key(event, "enter") || x::term::is_key(event, "tab")) {
        this->_filtering = false;
        return true;
    }
    if (x::term::is_key(event, "escape")) {
        this->_filtering = false;
        this->_filter.set("");
    } else if (!this->_filter.handle(event))
        return false;
    this->filter_();
    return true;
}

bool xscene::ui::tty::Tty::scroll_(const x::term::Event& event)
{
    const std::size_t page = static_cast<std::size_t>(std::max(this->_detailsArea.h - 3, 1));
    std::size_t up = 0;
    std::size_t down = 0;

    if (const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event)) {
        if (mouse->action != x::term::MouseAction::Press || !this->_detailsArea.contains(mouse->at)) return false;
        if (mouse->button == x::term::MouseButton::WheelUp) up = WHEEL;
        else if (mouse->button == x::term::MouseButton::WheelDown) down = WHEEL;
        else if (mouse->button != x::term::MouseButton::Left) return false;
        this->_focus = this->_focus || mouse->button == x::term::MouseButton::Left;
    } else {
        if (!this->_focus) return false;
        if (x::term::is_key(event, "up")) up = 1;
        else if (x::term::is_key(event, "down")) down = 1;
        else if (x::term::is_key(event, "pageup")) up = page;
        else if (x::term::is_key(event, "pagedown")) down = page;
        else if (x::term::is_key(event, "home")) up = this->_scroll;
        else if (x::term::is_key(event, "end")) {
            this->_follow = true; // the next draw clamps to the last page
            return true;
        } else
            return false;
    }
    if (up == 0 && down == 0) return true;
    this->_follow = false;
    this->_scroll = this->_scroll - std::min(up, this->_scroll) + down;
    return true;
}

void xscene::ui::tty::Tty::key_(const x::term::Event& event)
{
    const std::size_t selected = this->_list.selected();

    if (x::term::is_key(event, "ctrl+c")) {
        this->quit_();
        return;
    }
    if (this->_filtering && !this->_loading && this->typing_(event)) return;
    // Escape leaves one thing at a time: the details, the filter, then the interface
    if (x::term::is_key(event, "escape") && this->_focus) {
        this->_focus = false;
        return;
    }
    if (x::term::is_key(event, "escape") && !this->_filter.text().empty() && !this->_loading) {
        this->_filter.set("");
        this->filter_();
        return;
    }
    if (x::term::is_key(event, "q") || x::term::is_key(event, "escape")) {
        this->quit_();
        return;
    }
    if (x::term::is_key(event, "tab")) {
        this->_focus = !this->_focus;
        return;
    }
    if (this->scroll_(event)) return;
    if (this->_list.handle(event)) {
        this->_focus = false;
        if (this->_list.selected() != selected && !this->_loading) this->select_();
        return;
    }
    if (x::term::is_key(event, "?")) {
        this->help_();
        return;
    }
    if (this->_loading) return;
    if (x::term::is_key(event, "enter")) this->ask_();
    else if (x::term::is_key(event, "r")) this->refresh();
    else if (x::term::is_key(event, "/") && !this->_all.empty()) {
        this->_filtering = true;
        this->_focus = false;
    } else if (x::term::is_key(event, "n")) {
        this->_question = Question::Create;
        this->_dialog = x::term::Dialog::input(this->_texts.get("tty.ask.new"));
    } else if (x::term::is_key(event, "s")) {
        this->_question = Question::Snapshot;
        this->_dialog = x::term::Dialog::input(this->_texts.get("tty.ask.snapshot"));
    } else if (x::term::is_key(event, "c")) {
        this->close_();
    } else if (x::term::is_key(event, "f") && !this->_left.empty()) {
        // Only here, after the closing: the second thread is done
        this->_closing = this->_left;
        this->_question = Question::Force;
        this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.force"), listed(this->_closing));
    } else if (x::term::is_key(event, "e")) {
        this->_edit = this->chosen_();
    } else if (x::term::is_key(event, "d") && !this->_names.empty()) {
        this->_question = Question::Remove;
        this->_dialog = x::term::Dialog::confirm(this->_texts.get("tty.ask.delete", {{"name", this->chosen_()}}));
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
    std::vector<std::string> status;
    std::vector<x::term::Hint> hints;
    std::optional<x::term::Point> cursor;
    x::term::Tone tone = x::term::Tone::Muted;
    bool left = false;

    {
        const std::lock_guard lock(this->_lock);
        status = x::term::wrap_text(this->_status, std::max(size.cols - 2, 1));
        tone = this->_tone;
        left = !this->_left.empty();
    }
    if (status.size() > STATUS_ROWS) {
        status.resize(STATUS_ROWS);
        status.back() = x::term::fit_text(status.back() + " …", std::max(size.cols - 2, 1));
    }
    const int rows = static_cast<int>(std::max<std::size_t>(status.size(), 1));
    const int height = std::max(size.rows - rows - 1, 3); // status and hints below

    grid.fill({0, 0, size.cols, size.rows}, this->_theme.style());
    x::term::Rect listed = x::term::draw_frame(grid, {0, 0, width, height}, this->_texts.get("tty.scenes"), this->_theme);
    const bool filtered = this->_filtering || !this->_filter.text().empty();
    if (filtered && listed.h > 1) {
        --listed.h;
        (void)grid.text(listed.x, listed.y + listed.h, "/", this->_theme.style(x::term::Tone::Accent));
        const x::term::Rect field = {listed.x + 1, listed.y + listed.h, std::max(listed.w - 1, 0), 1};
        if (this->_filtering) cursor = this->_filter.draw(grid, field, this->_theme);
        else (void)grid.text(field.x, field.y, this->_filter.text(), this->_theme.style(), field.w);
    }
    this->_list.draw(grid, listed, [this](const std::size_t i) {return x::term::ListRow{this->_names[i], "", x::term::Tone::Normal};}, this->_theme);
    if (this->_names.empty()) (void)grid.text(listed.x, listed.y, this->_texts.get(this->_all.empty() ? "tty.none" : "tty.nomatch"), this->_theme.style(x::term::Tone::Muted), listed.w);

    {
        const std::lock_guard lock(this->_lock);
        const int inner = std::max(size.cols - width - 4, 1);
        const std::size_t shown = static_cast<std::size_t>(std::max(height - 2, 0));
        std::vector<std::string> body;

        if (this->_all.empty() && this->_details.empty() && !this->_loading) {
            for (const char* key: {"tty.empty", "tty.empty.snapshot", "tty.empty.new"}) {
                wrap_into(this->_texts.get(key), inner, body);
                if (body.size() > 0 && std::string_view(key) == "tty.empty") body.emplace_back();
            }
        } else {
            for (const std::string& line: this->_details)
                wrap_into(line, inner, body);
        }
        const std::size_t last = body.size() > shown ? body.size() - shown : 0;
        if (this->_follow) this->_scroll = last;
        this->_scroll = std::min(this->_scroll, last);

        const std::string note = last == 0 ? "" : std::to_string(this->_scroll + 1) + "-" + std::to_string(this->_scroll + shown) + "/" + std::to_string(body.size());
        this->_detailsArea = {width, 0, size.cols - width, height};
        const x::term::Rect inside = x::term::draw_frame(grid, this->_detailsArea, (this->_focus ? "> " : "") + this->_detailsTitle, this->_theme, x::term::Border::Rounded, note);
        for (std::size_t i = this->_scroll; i < body.size() && i - this->_scroll < shown; ++i)
            (void)grid.text(inside.x, inside.y + static_cast<int>(i - this->_scroll), body[i], this->_theme.style(), inside.w);
    }
    for (std::size_t i = 0; i < status.size(); ++i)
        (void)grid.text(1, size.rows - 1 - rows + static_cast<int>(i), status[i], this->_theme.style(tone), size.cols - 2);

    // The keys of what is being done, the first ones kept in a narrow terminal
    const std::function<void(const char*, const char*)> hint = [this, &hints](const char* key, const char* label) {
        hints.push_back({key, this->_texts.get(std::string("tty.hint.") + label), {}});
    };
    if (this->_loading) {
        hint("tab", this->_focus ? "list" : "details");
        hint("?", "help");
    } else if (this->_filtering) {
        hint("enter", "keep");
        hint("esc", "clear");
    } else if (this->_focus) {
        hint("↑↓", "scroll");
        hint("tab", "list");
        hint("enter", "load");
        hint("?", "help");
        hint("q", "quit");
    } else if (this->_all.empty()) {
        hint("s", "snapshot");
        hint("n", "new");
        hint("?", "help");
        hint("q", "quit");
    } else {
        if (left) hint("f", "force");
        hint("enter", "load");
        hint("s", "snapshot");
        hint("n", "new");
        hint("/", "filter");
        hint("?", "help");
        hint("q", "quit");
        hint("c", "close");
        hint("e", "edit");
        hint("d", "delete");
        hint("r", "refresh");
    }
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, this->_theme);

    if (this->_dialog.has_value()) return this->_dialog->draw(grid, this->_theme, this->_texts);
    return cursor;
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
            this->say_(this->_texts.get("tty.edited", {{"name", name}}), x::term::Tone::Ok);
        } catch (const std::exception& e) {
            this->say_(xscene::system::error_text(e), x::term::Tone::Danger);
        }
        this->refresh();
    }
}

xscene::ui::tty::Tty::Tty(xscene::manage::Manager& manager, const x::term::Theme& theme, const x::design::Language language)
: _manager{manager}, _theme{theme}, _texts{xscene::ui::tty::tty_texts(language)}
{
    this->_manager.describeIn(language);
}
