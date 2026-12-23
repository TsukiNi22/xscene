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
##  @file MainWindow.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/apply/ApplyType.hpp"
#include "xscene/ui/gui/ClosingDialog.hpp"
#include "xscene/core/scene/describe.hpp"
#include "xscene/core/system/errors.hpp"
#include "xscene/ui/gui/MainWindow.hpp"
#include "xscene/ui/gui/review.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/design/shortcuts.hpp>
#include <x/ui/theme/Theme.hpp>
#include <x/ui/theme/icons.hpp>
#include <x/design/colors.hpp>
#include <QDesktopServices>
#include <QSignalBlocker>
#include <QApplication>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMetaObject>
#include <QLineEdit>
#include <algorithm>
#include <exception>
#include <optional>
#include <QDialog>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <QIcon>
#include <QDir>
#include <QUrl>

static constexpr int WINDOW_WIDTH = 860;
static constexpr int WINDOW_HEIGHT = 520;
static constexpr int LIST_WIDTH = 240;

// The list shown before closing
_nodiscard static QString listed(const std::vector<xscene::apply::Target>& targets)
{
    QString text;

    for (const xscene::apply::Target& target: targets)
        text += u'\n' + QString::fromStdString(xscene::apply::describe_target(target));
    return text;
}

void xscene::ui::gui::MainWindow::build_(void)
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* body = new QHBoxLayout();
    QVBoxLayout* shown = new QVBoxLayout();
    QHBoxLayout* actions = new QHBoxLayout();
    const std::function<void(const char*, const x::ui::ButtonKind, const std::function<void(void)>&)> add = [this, actions](const char* key, const x::ui::ButtonKind kind, const std::function<void(void)>& run) {
        QPushButton* button = x::ui::make_button(x::ui::translate(this->_texts, key), kind, std::nullopt, this);
        (void)QObject::connect(button, &QPushButton::clicked, this, [this, run](void) {this->guard_(run);});
        actions->addWidget(button);
        this->_buttons.push_back(button);
    };

    this->_scenes = new QListWidget(this);
    this->_scenes->setFixedWidth(LIST_WIDTH);
    this->_scenes->setAccessibleName(x::ui::translate(this->_texts, "gui.title"));
    x::ui::decorate_view(this->_scenes);
    this->_title = x::ui::make_label(QString(), x::ui::Role::Subtitle, this);
    this->_details = new QPlainTextEdit(this);
    this->_details->setReadOnly(true);

    add("gui.load", x::ui::ButtonKind::Primary, [this](void) {this->load_(this->chosen());});
    add("gui.close", x::ui::ButtonKind::Normal, [this](void) {this->close_(this->chosen());});
    add("gui.snapshot", x::ui::ButtonKind::Normal, [this](void) {this->snapshot_();});
    add("gui.new", x::ui::ButtonKind::Normal, [this](void) {this->create_();});
    add("gui.edit", x::ui::ButtonKind::Normal, [this](void) {this->edit_(this->chosen());});
    add("gui.import", x::ui::ButtonKind::Normal, [this](void) {this->import_();});
    actions->addStretch(1);
    add("gui.remove", x::ui::ButtonKind::Danger, [this](void) {this->remove_(this->chosen());});

    shown->addWidget(this->_title);
    shown->addWidget(this->_details, 1);
    body->addWidget(this->_scenes);
    body->addLayout(shown, 1);
    page->addWidget(x::ui::make_page_head(x::ui::translate(this->_texts, "gui.title"), x::ui::translate(this->_texts, "gui.subtitle"), this));
    page->addLayout(body, 1);
    page->addLayout(actions);

    (void)QObject::connect(this->_scenes, &QListWidget::currentItemChanged, this, [this](void) {
        if (!this->_loading) this->select_();
    });
    (void)QObject::connect(this->_scenes, &QListWidget::itemActivated, this, [this](void) {
        this->guard_([this](void) {this->load_(this->chosen());});
    });
    x::ui::add_shortcut(this, "quit", [](void) {QApplication::quit();});
    x::ui::add_shortcut(this, "close", [this](void) {(void)this->close();});
    x::ui::add_shortcut(this, "new", [this](void) {this->guard_([this](void) {this->create_();});});
    x::ui::add_shortcut(this, "refresh", [this](void) {
        this->guard_([this](void) {
            this->_reported = false;
            this->refresh_();
        });
    });
    x::ui::add_shortcut(this, "help", [this](void) {this->help_();});
}

void xscene::ui::gui::MainWindow::help_(void)
{
    std::vector<x::design::Shortcut> shortcuts;

    for (const char* id: {"new", "refresh", "close", "quit", "help"}) {
        const x::design::Shortcut* shortcut = x::design::find_shortcut(id);
        if (shortcut != nullptr) shortcuts.push_back(*shortcut);
    }
    QDialog* dialog = x::ui::make_shortcuts_dialog(this->_texts, shortcuts, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
}

_nodiscard std::string xscene::ui::gui::MainWindow::chosen(void) const
{
    const QListWidgetItem* item = this->_scenes->currentItem();

    return item == nullptr ? std::string() : item->data(Qt::UserRole).toString().toStdString();
}

void xscene::ui::gui::MainWindow::refresh_(void)
{
    const std::string kept = this->chosen();
    const std::vector<std::string> names = this->_manager.names();

    {
        const QSignalBlocker blocker(this->_scenes);
        this->_scenes->clear();
        for (const std::string& name: names) {
            QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(name), this->_scenes);
            item->setData(Qt::UserRole, QString::fromStdString(name));
            if (name == kept) this->_scenes->setCurrentItem(item);
        }
        if (this->_scenes->currentItem() == nullptr && this->_scenes->count() > 0) this->_scenes->setCurrentRow(0);
    }
    if (!this->_reported || this->chosen() != kept) this->select_();
    this->entries_();
}

void xscene::ui::gui::MainWindow::select_(void)
{
    const std::string name = this->chosen();
    QString title = QString::fromStdString(name);
    QString details;

    this->_reported = false;
    if (name.empty()) {
        this->_title->setText(QString());
        this->_details->setPlainText(x::ui::translate(this->_texts, "gui.empty"));
        return;
    }
    try {
        const xscene::manage::Review review = this->_manager.review(name);
        for (const std::string& line: review.lines)
            details += QString::fromStdString(line) + u'\n';
        if (!review.approved) title = this->text_(review.changed ? "gui.changed" : "gui.unapproved", name);
    } catch (const std::exception& e) {
        // An invalid scene stays listed: it can be edited or removed
        details = QString::fromStdString(xscene::system::error_text(e));
        title = this->text_("gui.invalid", name);
    }
    this->_title->setText(title);
    this->_details->setPlainText(details);
}

void xscene::ui::gui::MainWindow::entries_(void)
{
    if (!this->_tray) return;
    for (QAction* entry: this->_entries)
        delete entry; // removed from the menu with it
    this->_entries.clear();
    for (const std::string& name: this->_manager.names()) {
        this->_entries.push_back(this->_tray->add(this->text_("gui.tray.load", name), [this, name](void) {
            this->guard_([this, name](void) {this->load_(name);});
        }));
    }
    this->_entries.push_back(this->_tray->add(x::ui::translate(this->_texts, "gui.tray.snapshot"), [this](void) {
        this->guard_([this](void) {this->snapshot_();});
    }));
}

void xscene::ui::gui::MainWindow::busy_(const bool loading)
{
    this->_loading = loading;
    for (QPushButton* button: this->_buttons)
        button->setEnabled(!loading);
    for (QAction* entry: this->_entries)
        entry->setEnabled(!loading);
}

void xscene::ui::gui::MainWindow::guard_(const std::function<void(void)>& action)
{
    if (this->_asking) return;
    if (this->_loading) {
        this->toast_(x::ui::translate(this->_texts, "gui.busy"), x::ui::Tone::Warn);
        return;
    }
    this->_asking = true;
    try {
        action();
    } catch (const std::exception& e) {
        this->toast_(QString::fromStdString(xscene::system::error_text(e)), x::ui::Tone::Danger);
    }
    this->_asking = false;
}

void xscene::ui::gui::MainWindow::toast_(const QString& text, const x::ui::Tone tone)
{
    if (this->isVisible()) x::ui::show_toast(this, text, tone);
    else if (this->_tray) this->_tray->notify("xscene", text);
}

void xscene::ui::gui::MainWindow::load_(const std::string& name)
{
    if (name.empty()) return;
    const xscene::manage::Review review = this->_manager.review(name);
    if (!review.approved) {
        if (!xscene::ui::gui::ask_approval(this, this->_texts, review)) return;
        this->_manager.approve(review);
    }

    const std::vector<xscene::apply::Target> others = this->_manager.others(name);
    // Refused: loaded with the others left open. Cancelled in the popup: nothing is loaded
    if (!others.empty()
        && x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "gui.close"), x::ui::translate(this->_texts, "gui.close.others") + listed(others), true)
        && !this->closing_(others)
    ) return;

    this->start_(name, false, [this, name](xscene::apply::Progress progress) {return this->_manager.load(name, false, std::move(progress));});
}

_nodiscard bool xscene::ui::gui::MainWindow::closing_(const std::vector<xscene::apply::Target>& targets)
{
    xscene::ui::gui::ClosingDialog dialog(this->_manager.closer(), targets, this->_texts, this);

    return dialog.exec() == QDialog::Accepted;
}

void xscene::ui::gui::MainWindow::close_(const std::string& name)
{
    if (name.empty()) return;
    const xscene::apply::Record record = this->_manager.opened(name);
    if (record.targets.empty()) {
        this->toast_(this->text_("gui.nothing", name), x::ui::Tone::Warn);
        return;
    }
    if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "gui.close"), this->text_("gui.close.opened", name) + listed(record.targets), true)) return;
    if (this->closing_(record.targets)) this->toast_(this->text_("gui.closed", name), x::ui::Tone::Ok);
}

void xscene::ui::gui::MainWindow::start_(const std::string& name, const bool restoring, std::function<xscene::apply::LoadReport(xscene::apply::Progress)> work)
{
    if (this->_loader.joinable()) this->_loader.join(); // the one before, ended
    this->busy_(true);
    this->_title->setText(this->text_("gui.loading", name));
    this->_details->clear();
    this->_loader = std::jthread([this, name, restoring, work = std::move(work)](void) {
        bool ok = false;
        std::string error;

        try {
            ok = work([this](const xscene::apply::ItemReport& item) {
                const QString line = QString::fromStdString(std::string(xscene::apply::status_name(item.status)) + "  " + item.label + (item.detail.empty() ? "" : ": " + item.detail));
                (void)QMetaObject::invokeMethod(this, [this, line](void) {this->_details->appendPlainText(line);}, Qt::QueuedConnection);
            }).ok();
        } catch (const std::exception& e) {
            error = xscene::system::error_text(e);
        }
        (void)QMetaObject::invokeMethod(this, [this, name, restoring, ok, error](void) {this->loaded_(name, restoring, ok, error);}, Qt::QueuedConnection);
    });
}

// The lines of the load stay shown until another scene is chosen
void xscene::ui::gui::MainWindow::loaded_(const std::string& name, const bool restoring, const bool ok, const std::string& error)
{
    this->busy_(false);
    this->_reported = true;
    this->_title->setText(QString::fromStdString(name));
    if (!error.empty()) {
        this->toast_(QString::fromStdString(error), x::ui::Tone::Danger);
        return;
    }
    // Offered again by "xscene restore" as long as it was not fully done
    if (restoring && ok) this->guard_([this](void) {this->_manager.forgetSession();});
    this->toast_(this->text_(ok ? "gui.loaded" : "gui.failed", name), ok ? x::ui::Tone::Ok : x::ui::Tone::Warn);
}

void xscene::ui::gui::MainWindow::offerRestore(void)
{
    this->guard_([this](void) {
        const std::optional<xscene::scene::Scene> previous = this->_manager.previousSession();
        if (!previous.has_value() || this->_manager.sessionDismissed()) return;

        QString lines = x::ui::translate(this->_texts, "gui.restore.question");
        for (const std::string& line: xscene::scene::describe_scene(*previous))
            lines += u'\n' + QString::fromStdString(line);
        if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "gui.restore"), lines, false)) {
            this->_manager.dismissSession();
            return;
        }
        const std::string name = this->_texts.get("gui.restore.name");
        this->start_(name, true, [this](xscene::apply::Progress progress) {return this->_manager.restore(false, std::move(progress));});
    });
}

void xscene::ui::gui::MainWindow::snapshotAutomatically_(void)
{
    // Not under an open question nor a load, which talk to the desktop too
    if (this->_asking || this->_loading) return;
    this->guard_([this](void) {
        if (this->_manager.settings().autoSnapshot) (void)this->_manager.saveSession();
    });
}

void xscene::ui::gui::MainWindow::snapshot_(void)
{
    bool accepted = false;
    const std::string name = QInputDialog::getText(this, x::ui::translate(this->_texts, "gui.snapshot"), x::ui::translate(this->_texts, "gui.name"), QLineEdit::Normal, QString(), &accepted).trimmed().toStdString();
    bool overwrite = false;

    if (!accepted || name.empty()) return;
    if (this->_manager.contains(name)) {
        if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "gui.snapshot"), this->text_("gui.replace", name), true)) return;
        overwrite = true;
    }
    (void)this->_manager.snapshot(name, overwrite, false);
    this->refresh_();
    this->toast_(this->text_("gui.saved", name), x::ui::Tone::Ok);
}

void xscene::ui::gui::MainWindow::create_(void)
{
    bool accepted = false;
    const std::string name = QInputDialog::getText(this, x::ui::translate(this->_texts, "gui.new"), x::ui::translate(this->_texts, "gui.name"), QLineEdit::Normal, QString(), &accepted).trimmed().toStdString();

    if (!accepted || name.empty()) return;
    this->_manager.create(name);
    this->refresh_();
    this->edit_(name);
}

// No terminal here: the application of the desktop for the file, the scene approved again at its next load
void xscene::ui::gui::MainWindow::edit_(const std::string& name)
{
    if (name.empty()) return;
    const std::string file = this->_manager.file(name).string();
    this->_reported = false;
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(file)))) this->toast_(this->text_("gui.editor", file), x::ui::Tone::Warn);
}

void xscene::ui::gui::MainWindow::import_(void)
{
    const QString path = QFileDialog::getOpenFileName(this, x::ui::translate(this->_texts, "gui.import"), QDir::homePath(), "TOML (*.toml);;* (*)");

    if (path.isEmpty()) return;
    const xscene::manage::Review review = this->_manager.reviewFile(path.toStdString(), "");
    if (!xscene::ui::gui::ask_approval(this, this->_texts, review)) return;
    this->_manager.add(review);
    this->refresh_();
    this->toast_(this->text_("gui.added", review.name), x::ui::Tone::Ok);
}

void xscene::ui::gui::MainWindow::remove_(const std::string& name)
{
    if (name.empty()) return;
    if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "gui.remove"), this->text_("gui.delete", name), true)) return;
    this->_manager.remove(name);
    this->refresh_();
    this->toast_(this->text_("gui.removed", name), x::ui::Tone::Ok);
}

void xscene::ui::gui::MainWindow::closeEvent(QCloseEvent* event)
{
    // Without a tray, closing quits: not while a scene loads
    if (!this->_trayShown && this->_loading) {
        this->toast_(x::ui::translate(this->_texts, "gui.busy"), x::ui::Tone::Warn);
        event->ignore();
        return;
    }
    event->accept();
}

void xscene::ui::gui::MainWindow::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() != QEvent::ActivationChange || !this->isActiveWindow() || this->_loading || this->_asking) return;
    this->guard_([this](void) {this->refresh_();});
}

_nodiscard bool xscene::ui::gui::MainWindow::showTray(void)
{
    this->_trayShown = this->_tray->show();
    return this->_trayShown;
}

xscene::ui::gui::MainWindow::MainWindow(xscene::manage::Manager& manager, const x::design::Texts& texts, QWidget* parent)
: QWidget(parent), _manager{manager}, _texts{texts}
{
    const QIcon icon = QIcon::fromTheme("xscene", x::ui::make_icon(x::ui::Icon::Devices, x::ui::Theme::color(x::design::Color::Accent)));

    this->setWindowTitle("xscene");
    this->setWindowIcon(icon);
    this->resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    this->_tray = std::make_unique<x::ui::Tray>(icon, this, this->_texts, [](void) {QApplication::quit();});
    this->build_();
    this->guard_([this](void) {this->refresh_();});

    this->_automatic = new QTimer(this);
    (void)QObject::connect(this->_automatic, &QTimer::timeout, this, [this](void) {this->snapshotAutomatically_();});
    this->guard_([this](void) {
        this->_automatic->start(std::chrono::minutes(std::max(this->_manager.settings().snapshotInterval, 1)));
    });
}
