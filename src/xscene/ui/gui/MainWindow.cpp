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
#include <QShortcut>
#include <QSaveFile>
#include <QMimeData>
#include <algorithm>
#include <exception>
#include <optional>
#include <QAction>
#include <QDialog>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <QFile>
#include <QFont>
#include <QMenu>
#include <QIcon>
#include <QDir>
#include <QUrl>

static constexpr int WINDOW_WIDTH = 900;
static constexpr int WINDOW_HEIGHT = 560;
static constexpr int LIST_WIDTH = 280;
static constexpr int GAP = 8;

// Of this window, with the ones of the design: the help lists them all
static constexpr x::design::Shortcut LOAD = {"xscene.load", "Return", "", "", "shortcut.load"};
static constexpr x::design::Shortcut SNAPSHOT = {"xscene.snapshot", "Ctrl+S", "", "", "shortcut.snapshot"};
static constexpr x::design::Shortcut EDIT = {"xscene.edit", "Ctrl+E", "", "", "shortcut.edit"};
static constexpr x::design::Shortcut IMPORT = {"xscene.import", "Ctrl+O", "", "", "shortcut.import"};
static constexpr x::design::Shortcut REMOVE = {"xscene.delete", "Del", "", "", "shortcut.delete"};

// The list shown before closing
_nodiscard static QString listed(const std::vector<xscene::apply::Target>& targets)
{
    QString text;

    for (const xscene::apply::Target& target: targets)
        text += u'\n' + QString::fromStdString(xscene::apply::describe_target(target));
    return text;
}

// The first scene file of what is dragged, "" = none
_nodiscard static QString scene_file(const QMimeData* data)
{
    for (const QUrl& url: data->urls())
        if (url.isLocalFile() && url.toLocalFile().endsWith(".toml", Qt::CaseInsensitive)) return url.toLocalFile();
    return QString();
}

void xscene::ui::gui::MainWindow::build_(void)
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* body = new QHBoxLayout();
    QVBoxLayout* left = new QVBoxLayout();
    QHBoxLayout* adding = new QHBoxLayout();
    const std::function<QPushButton*(QWidget*, const char*, const x::ui::ButtonKind, const char*, const std::function<void(void)>&)> make =
        [this](QWidget* parent, const char* key, const x::ui::ButtonKind kind, const char* tip, const std::function<void(void)>& run) {
        QPushButton* button = x::ui::make_button(x::ui::translate(this->_texts, key), kind, std::nullopt, parent);
        button->setToolTip(x::ui::translate(this->_texts, tip));
        (void)QObject::connect(button, &QPushButton::clicked, this, [this, run](void) {this->guard_(run);});
        this->_buttons.push_back(button);
        return button;
    };

    this->_search = new QLineEdit(this);
    this->_search->setPlaceholderText(x::ui::translate(this->_texts, "gui.search"));
    this->_search->setAccessibleName(x::ui::translate(this->_texts, "gui.search"));
    this->_search->setClearButtonEnabled(true);
    this->_scenes = new QListWidget(this);
    this->_scenes->setAccessibleName(x::ui::translate(this->_texts, "gui.title"));
    this->_scenes->setContextMenuPolicy(Qt::CustomContextMenu);
    x::ui::decorate_view(this->_scenes);
    adding->addWidget(make(this, "gui.snapshot", x::ui::ButtonKind::Normal, "gui.tip.snapshot", [this](void) {this->snapshot_();}));
    adding->addWidget(make(this, "gui.new", x::ui::ButtonKind::Normal, "gui.tip.new", [this](void) {this->create_();}));
    adding->addWidget(make(this, "gui.import", x::ui::ButtonKind::Normal, "gui.tip.import", [this](void) {this->import_();}));
    left->setSpacing(GAP);
    left->addWidget(this->_search);
    left->addWidget(this->_scenes, 1);
    left->addLayout(adding);

    // The chosen scene
    this->_shown = new QWidget(this);
    QVBoxLayout* shown = new QVBoxLayout(this->_shown);
    QHBoxLayout* actions = new QHBoxLayout();
    this->_title = x::ui::make_label(QString(), x::ui::Role::Body, this->_shown);
    this->_title->setTextFormat(Qt::PlainText);
    this->_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); // a long name never widens the window
    this->_title->setWordWrap(true);
    QFont bold = this->_title->font();
    bold.setBold(true);
    this->_title->setFont(bold);
    this->_details = new QPlainTextEdit(this->_shown);
    this->_details->setObjectName("mono"); // the indentation says what belongs to what
    this->_details->setReadOnly(true);
    actions->addWidget(make(this->_shown, "gui.load", x::ui::ButtonKind::Primary, "gui.tip.load", [this](void) {this->load_(this->chosen());}));
    actions->addWidget(make(this->_shown, "gui.close", x::ui::ButtonKind::Normal, "gui.tip.close", [this](void) {this->close_(this->chosen());}));
    actions->addWidget(make(this->_shown, "gui.edit", x::ui::ButtonKind::Normal, "gui.tip.edit", [this](void) {this->edit_(this->chosen());}));
    actions->addStretch(1);
    actions->addWidget(make(this->_shown, "gui.remove", x::ui::ButtonKind::Danger, "gui.tip.remove", [this](void) {this->remove_(this->chosen());}));
    shown->setContentsMargins(0, 0, 0, 0);
    shown->setSpacing(GAP);
    shown->addWidget(this->_title);
    shown->addWidget(this->_details, 1);
    shown->addLayout(actions);

    // No scene to show: what to do is said, with the two ways to start
    this->_empty = new QWidget(this);
    this->_start = new QWidget(this->_empty);
    QVBoxLayout* empty = new QVBoxLayout(this->_empty);
    QHBoxLayout* start = new QHBoxLayout(this->_start);
    this->_emptyText = x::ui::make_label(QString(), x::ui::Role::Muted, this->_empty);
    this->_emptyText->setTextFormat(Qt::PlainText);
    this->_emptyText->setAlignment(Qt::AlignCenter);
    start->addStretch(1);
    start->addWidget(make(this->_start, "gui.empty.snapshot", x::ui::ButtonKind::Primary, "gui.tip.snapshot", [this](void) {this->snapshot_();}));
    start->addWidget(make(this->_start, "gui.empty.new", x::ui::ButtonKind::Normal, "gui.tip.new", [this](void) {this->create_();}));
    start->addStretch(1);
    empty->addStretch(1);
    empty->addWidget(this->_emptyText);
    empty->addWidget(this->_start);
    empty->addStretch(1);
    this->_empty->hide();

    QWidget* list = new QWidget(this);
    list->setLayout(left);
    left->setContentsMargins(0, 0, 0, 0);
    list->setFixedWidth(LIST_WIDTH);
    body->addWidget(list);
    body->addWidget(this->_shown, 1);
    body->addWidget(this->_empty, 1);
    page->addWidget(x::ui::make_page_head(x::ui::translate(this->_texts, "gui.title"), x::ui::translate(this->_texts, "gui.subtitle"), this));
    page->addLayout(body, 1);

    (void)QObject::connect(this->_search, &QLineEdit::textChanged, this, [this](void) {
        const std::string kept = this->chosen();
        {
            const QSignalBlocker blocker(this->_scenes);
            this->filter_();
        }
        if (!this->_loading && this->chosen() != kept) this->select_();
    });
    // Enter goes to the list, it does not load what was only searched
    (void)QObject::connect(this->_search, &QLineEdit::returnPressed, this, [this](void) {this->_scenes->setFocus();});
    (void)QObject::connect(this->_scenes, &QListWidget::currentItemChanged, this, [this](void) {
        if (!this->_loading) this->select_();
    });
    (void)QObject::connect(this->_scenes, &QListWidget::itemActivated, this, [this](void) {
        this->guard_([this](void) {this->load_(this->chosen());});
    });
    (void)QObject::connect(this->_scenes, &QListWidget::customContextMenuRequested, this, [this](const QPoint& at) {this->menu_(at);});
    this->shortcuts_();
    this->_scenes->setFocus();
}

void xscene::ui::gui::MainWindow::shortcuts_(void)
{
    x::ui::add_shortcut(this, "quit", [](void) {QApplication::quit();});
    x::ui::add_shortcut(this, "close", [this](void) {(void)this->close();});
    x::ui::add_shortcut(this, "new", [this](void) {this->guard_([this](void) {this->create_();});});
    x::ui::add_shortcut(this, "search", [this](void) {
        this->_search->setFocus();
        this->_search->selectAll();
    });
    x::ui::add_shortcut(this, "refresh", [this](void) {
        this->guard_([this](void) {
            this->_reported = false;
            this->refresh_();
        });
    });
    x::ui::add_shortcut(this, "help", [this](void) {this->help_();});
    x::ui::add_shortcut(this, SNAPSHOT, [this](void) {this->guard_([this](void) {this->snapshot_();});});
    x::ui::add_shortcut(this, EDIT, [this](void) {this->guard_([this](void) {this->edit_(this->chosen());});});
    x::ui::add_shortcut(this, IMPORT, [this](void) {this->guard_([this](void) {this->import_();});});
    // Only from the list: elsewhere the key deletes text
    QShortcut* remove = new QShortcut(QKeySequence(Qt::Key_Delete), this->_scenes, nullptr, nullptr, Qt::WidgetShortcut);
    (void)QObject::connect(remove, &QShortcut::activated, this, [this](void) {this->guard_([this](void) {this->remove_(this->chosen());});});
    QShortcut* clear = new QShortcut(QKeySequence(Qt::Key_Escape), this->_search, nullptr, nullptr, Qt::WidgetShortcut);
    (void)QObject::connect(clear, &QShortcut::activated, this, [this](void) {
        this->_search->clear();
        this->_scenes->setFocus();
    });
}

void xscene::ui::gui::MainWindow::menu_(const QPoint& at)
{
    QListWidgetItem* item = this->_scenes->itemAt(at);

    if (item == nullptr || this->_loading) return;
    this->_scenes->setCurrentItem(item);

    QMenu menu(this);
    const std::function<void(const char*, const x::design::Shortcut*, const std::function<void(void)>&)> add =
        [this, &menu](const char* key, const x::design::Shortcut* shortcut, const std::function<void(void)>& run) {
        // Shown beside the entry, the key itself is bound once by the window
        const QString keys = shortcut == nullptr ? QString() : u'\t' + QKeySequence(QString::fromUtf8(shortcut->keys.data(), static_cast<qsizetype>(shortcut->keys.size()))).toString(QKeySequence::NativeText);
        QAction* action = menu.addAction(x::ui::translate(this->_texts, key) + keys);
        (void)QObject::connect(action, &QAction::triggered, this, [this, run](void) {this->guard_(run);});
    };
    add("gui.load", &LOAD, [this](void) {this->load_(this->chosen());});
    add("gui.close", nullptr, [this](void) {this->close_(this->chosen());});
    add("gui.edit", &EDIT, [this](void) {this->edit_(this->chosen());});
    menu.addSeparator();
    add("gui.remove", &REMOVE, [this](void) {this->remove_(this->chosen());});
    (void)menu.exec(this->_scenes->viewport()->mapToGlobal(at));
}

void xscene::ui::gui::MainWindow::help_(void)
{
    std::vector<x::design::Shortcut> shortcuts = {LOAD, SNAPSHOT, EDIT, IMPORT, REMOVE};

    for (const char* id: {"new", "search", "refresh", "close", "quit", "help"}) {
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
            item->setToolTip(QString::fromStdString(name)); // whole, when the list cuts it
            if (name == kept) this->_scenes->setCurrentItem(item);
        }
        this->filter_();
    }
    if (!this->_reported || this->chosen() != kept) this->select_();
    this->entries_();
}

void xscene::ui::gui::MainWindow::filter_(void)
{
    const QString searched = this->_search->text().trimmed();
    QListWidgetItem* first = nullptr;

    for (int i = 0; i < this->_scenes->count(); ++i) {
        QListWidgetItem* item = this->_scenes->item(i);
        item->setHidden(!item->text().contains(searched, Qt::CaseInsensitive));
        if (first == nullptr && !item->isHidden()) first = item;
    }

    const QListWidgetItem* current = this->_scenes->currentItem();
    if (current == nullptr || current->isHidden()) this->_scenes->setCurrentItem(first);
}

void xscene::ui::gui::MainWindow::present_(const bool empty)
{
    this->_shown->setVisible(!empty);
    this->_empty->setVisible(empty);
}

void xscene::ui::gui::MainWindow::select_(void)
{
    const std::string name = this->chosen();
    QString title = QString::fromStdString(name);
    QString details;

    this->_reported = false;
    this->present_(name.empty());
    if (name.empty()) {
        const bool none = this->_scenes->count() == 0;
        this->_emptyText->setText(none ? x::ui::translate(this->_texts, "gui.empty") : this->text_("gui.search.none", this->_search->text().trimmed().toStdString()));
        this->_start->setVisible(none);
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
    this->present_(false);
    this->_title->setText(this->text_("gui.loading", name));
    this->_details->clear();
    this->_loader = std::jthread([this, name, restoring, work = std::move(work)](void) {
        bool ok = false;
        std::string error;

        try {
            ok = work([this](const xscene::apply::ItemReport& item) {
                const std::string status = this->_texts.get("status." + std::string(xscene::apply::status_name(item.status)));
                const QString line = QString::fromStdString(status + "  " + item.label + (item.detail.empty() ? "" : ": " + item.detail));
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
        for (const std::string& line: xscene::scene::describe_scene(*previous, this->_texts.language()))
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

    if (!path.isEmpty()) this->importFile_(path);
}

void xscene::ui::gui::MainWindow::importFile_(const QString& path)
{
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
    this->saveGeometry_();
    event->accept();
}

void xscene::ui::gui::MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    const QString path = scene_file(event->mimeData());

    if (!path.isEmpty()) event->acceptProposedAction();
}

void xscene::ui::gui::MainWindow::dropEvent(QDropEvent* event)
{
    const QString path = scene_file(event->mimeData());

    if (path.isEmpty()) return;
    event->acceptProposedAction();
    // Its question is asked once the drag has ended, the application it comes from is not held
    QTimer::singleShot(0, this, [this, path](void) {this->guard_([this, path](void) {this->importFile_(path);});});
}

void xscene::ui::gui::MainWindow::restoreGeometry_(void)
{
    QFile file(QString::fromStdString((this->_manager.options().state / "window.geometry").string()));

    if (file.open(QIODevice::ReadOnly)) (void)this->restoreGeometry(file.readAll());
}

// Lost when it cannot be written: nothing to tell for a window size
void xscene::ui::gui::MainWindow::saveGeometry_(void) const
{
    const QString folder = QString::fromStdString(this->_manager.options().state.string());

    if (!QDir().mkpath(folder)) return;
    QSaveFile file(folder + "/window.geometry");
    if (!file.open(QIODevice::WriteOnly)) return;
    (void)file.write(this->saveGeometry());
    (void)file.commit();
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
    this->restoreGeometry_();
    this->setAcceptDrops(true);
    this->_manager.describeIn(this->_texts.language());
    this->_tray = std::make_unique<x::ui::Tray>(icon, this, this->_texts, [](void) {QApplication::quit();});
    this->build_();
    this->guard_([this](void) {this->refresh_();});

    this->_automatic = new QTimer(this);
    (void)QObject::connect(this->_automatic, &QTimer::timeout, this, [this](void) {this->snapshotAutomatically_();});
    this->guard_([this](void) {
        this->_automatic->start(std::chrono::minutes(std::max(this->_manager.settings().snapshotInterval, 1)));
    });
}

xscene::ui::gui::MainWindow::~MainWindow(void)
{
    this->saveGeometry_(); // quit by the tray or the keyboard: never closed
}
