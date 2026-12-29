/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file shots.cpp

File Description:
##  Pictures of every window and terminal view, to be looked at
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/ClosingDialog.hpp"
#include "xscene/ui/gui/RecordDialog.hpp"
#include "xscene/ui/gui/LoginDialog.hpp"
#include "xscene/ui/gui/MainWindow.hpp"
#include "xscene/ui/gui/texts.hpp"
#include "fakes/ManagerBench.hpp"
#include "xscene/ui/tty/Tty.hpp"
#include "fakes/Application.hpp"
#include "fakes/Fakes.hpp"
#include <x/term/tui/theme/Theme.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/theme/Theme.hpp>
#include <initializer_list>
#include <gtest/gtest.h>
#include <QApplication>
#include <QFontMetrics>
#include <QListWidget>
#include <QPushButton>
#include <string_view>
#include <functional>
#include <QLineEdit>
#include <QShortcut>
#include <QPainter>
#include <QDialog>
#include <QImage>
#include <QTimer>
#include <string>

// XSCENE_SHOTS=<folder> writes the pictures there, the tests are skipped without it
static QString folder(void)
{
    return qEnvironmentVariable("XSCENE_SHOTS");
}

static void save(const QImage& image, const std::string& name)
{
    EXPECT_TRUE(image.save(folder() + "/" + QString::fromStdString(name) + ".png")) << name;
}

static void picture(QWidget& widget, const std::string& name, const QSize size = {})
{
    if (size.isValid()) widget.resize(size);
    widget.show();
    QApplication::processEvents();
    save(widget.grab().toImage(), name);
}

// The dialog an action opens: pictured, then dismissed
static void picture_modal(const std::string& name, const std::function<void(void)>& action)
{
    QTimer::singleShot(200, qApp, [name] {
        QWidget* dialog = QApplication::activeModalWidget();

        if (dialog == nullptr) return;
        save(dialog->grab().toImage(), name);
        dialog->close();
    });
    action();
}

static QPushButton* button(const QWidget& window, const std::string& text)
{
    for (QPushButton* one: window.findChildren<QPushButton*>())
        if (one->text() == QString::fromStdString(text)) return one;
    return nullptr;
}

static void click(const std::string& name, QWidget& window, const std::string& text)
{
    QPushButton* found = button(window, text);

    ASSERT_NE(found, nullptr) << text;
    picture_modal(name, [found] {found->click();});
}

// What the window shows besides its buttons: a search, an invalid scene, the menu of the list, the keys
static void states(QWidget& window, const std::string& suffix)
{
    QLineEdit* search = window.findChild<QLineEdit*>();
    QListWidget* list = window.findChild<QListWidget*>();

    ASSERT_NE(search, nullptr);
    ASSERT_NE(list, nullptr);
    search->setText("zzz");
    picture(window, "main-search-none" + suffix);
    search->setText("project-1");
    picture(window, "main-search" + suffix);
    search->clear();

    const QList<QListWidgetItem*> broken = list->findItems("broken", Qt::MatchExactly);
    ASSERT_FALSE(broken.isEmpty());
    list->setCurrentItem(broken.front());
    picture(window, "main-invalid" + suffix);
    QTimer::singleShot(200, qApp, [suffix] {
        QWidget* menu = QApplication::activePopupWidget();

        if (menu == nullptr) return;
        save(menu->grab().toImage(), "menu" + suffix);
        menu->close();
    });
    emit list->customContextMenuRequested(list->visualItemRect(broken.front()).center());

    for (QShortcut* shortcut: window.findChildren<QShortcut*>())
        if (shortcut->key() == QKeySequence(Qt::Key_F1)) emit shortcut->activated();
    QDialog* help = window.findChild<QDialog*>();
    ASSERT_NE(help, nullptr);
    picture(*help, "shortcuts" + suffix);
    help->close();
}

static const char* const WORK = R"(description = "The project of the week: editor, two terminals, the browser on the board"
close_others = true
keep = ["music-player"]

[[terminal]]
cwd = "~/projects/app"
tmux = "app"
run = ["git status", "cmake --build build --parallel 4 && ctest --test-dir build --output-on-failure"]

[[terminal]]
cwd = "~/projects/app/docs"

[[app]]
id = "editor"
files = ["~/projects/app/README.md"]
workspace = 2

[[macro]]
after = "app:editor"
keys = ["ctrl+p", "text:résumé € 🎉", "enter", "wait:500ms"]
)";

static void write_scenes(xscene::testing::ManagerBench& bench)
{
    bench.approved("work", WORK);
    bench.approved("music", "[[app]]\nid = \"editor\"\n");
    bench.approved("a-very-long-scene-name-for-the-quarterly-review-with-everything", "[[app]]\nid = \"editor\"\n");
    bench.manager.create("home");
    bench.write("home");
    bench.manager.create("broken");
    bench.write("broken", "nothing = \n");
    for (int i = 1; i <= 12; ++i)
        bench.approved("project-" + std::to_string(i), "[[app]]\nid = \"editor\"\n");
}

static void window_shots(const x::design::Language language, const std::string& suffix)
{
    const x::design::Texts texts = xscene::ui::gui::gui_texts(language);

    {
        xscene::testing::ManagerBench bench;
        xscene::ui::gui::MainWindow window(bench.manager, texts);

        picture(window, "main-empty-small" + suffix, {640, 420});
        picture(window, "main-empty-large" + suffix, {1400, 900});
    }
    {
        xscene::testing::ManagerBench bench;

        write_scenes(bench);
        xscene::ui::gui::MainWindow window(bench.manager, texts);
        picture(window, "main-default" + suffix);
        picture(window, "main-small" + suffix, {640, 420});
        picture(window, "main-large" + suffix, {1400, 900});
        click("new-name" + suffix, window, texts.get("gui.new"));
        click("snapshot-name" + suffix, window, texts.get("gui.snapshot"));
        click("delete-confirm" + suffix, window, texts.get("gui.remove"));
        states(window, suffix);
    }
    {
        xscene::testing::ManagerBench bench;

        bench.manager.create("work");
        bench.write("work", WORK);
        xscene::ui::gui::MainWindow window(bench.manager, texts);
        picture(window, "main-unapproved" + suffix);
        click("review" + suffix, window, texts.get("gui.load"));
    }
    {
        xscene::testing::ManagerBench bench;

        bench.processes.add(40, 1, "browser");
        bench.desktop.kept.insert(bench.desktop.open("a browser with a very long title - the board of the week - Mozilla Firefox", 40));
        xscene::apply::Closer closer = bench.manager.closer();
        const std::vector<xscene::apply::Target> targets = closer.others({});
        xscene::ui::gui::ClosingDialog closing(std::move(closer), targets, texts, nullptr);
        picture(closing, "closing" + suffix);
    }
    {
        xscene::testing::ManagerBench bench;
        xscene::ui::gui::LoginDialog login(bench.manager, texts, nullptr);

        picture(login, "login" + suffix);
    }
    {
        xscene::testing::FakeCapture capture;
        xscene::testing::FakeDesktop desktop;
        xscene::macro::Recorder recorder("work.open");
        xscene::macro::GlobalRecording recording(capture, desktop, recorder, "ctrl+alt+end");
        xscene::ui::gui::RecordDialog dialog(recording, recorder, texts, "ctrl+alt+end", nullptr);
        QPushButton* stop = button(dialog, texts.get("gui.record.stop"));

        ASSERT_NE(stop, nullptr);
        picture(dialog, "record" + suffix);
        capture.keys = {{"KeyH", "h"}, {"KeyI", "i"}, {"Enter", ""}};
        stop->click();
        picture(dialog, "record-review" + suffix);
    }
}

TEST(Shots, Windows)
{
    if (folder().isEmpty()) GTEST_SKIP() << "XSCENE_SHOTS is not set";
    xscene::testing::start_application();
    QApplication& application = *static_cast<QApplication*>(QApplication::instance());

    x::ui::Theme::apply(application, x::design::Mode::Light);
    x::ui::install_keyboard(application);
    for (const auto &[mode, scheme]: {std::pair{x::design::Mode::Light, "light"}, std::pair{x::design::Mode::Dark, "dark"}}) {
        x::ui::Theme::setMode(mode);
        window_shots(x::design::Language::En, std::string("-") + scheme + "-en");
        window_shots(x::design::Language::Fr, std::string("-") + scheme + "-fr");
    }
}

// The cells of a terminal interface as a picture
static QImage picture_of(const x::term::Grid& grid, const x::term::Theme& theme)
{
    QFont font(x::ui::monospace_family());

    font.setPixelSize(15);
    const QFontMetrics metrics(font);
    const int w = metrics.horizontalAdvance('M');
    const int h = metrics.lineSpacing();
    const std::uint32_t background = x::term::to_rgb(theme.bg, 0x000000);
    const std::uint32_t foreground = x::term::to_rgb(theme.text, 0xFFFFFF);
    QImage image(grid.size().cols * w, grid.size().rows * h, QImage::Format_RGB32);

    image.fill(QColor::fromRgb(background));
    QPainter painter(&image);
    for (int y = 0; y < grid.size().rows; ++y) {
        for (int x = 0; x < grid.size().cols; ++x) {
            const x::term::Cell& cell = grid.at(x, y);
            std::uint32_t fg = x::term::to_rgb(cell.style.fg, foreground);
            std::uint32_t bg = x::term::to_rgb(cell.style.bg, background);

            if (cell.style.has(x::term::Attribute::Inverse)) std::swap(fg, bg);
            if (cell.style.has(x::term::Attribute::Dim)) fg = x::term::blend(fg, bg, 0.4);
            painter.fillRect(x * w, y * h, w, h, QColor::fromRgb(bg));
        }
        for (int x = 0; x < grid.size().cols; ++x) {
            const x::term::Cell& cell = grid.at(x, y);
            std::uint32_t fg = x::term::to_rgb(cell.style.fg, foreground);
            std::string text;

            if (cell.style.has(x::term::Attribute::Inverse)) fg = x::term::to_rgb(cell.style.bg, background);
            x::term::append_cell(cell, text);
            font.setBold(cell.style.has(x::term::Attribute::Bold));
            painter.setFont(font);
            painter.setPen(QColor::fromRgb(fg));
            painter.drawText(x * w, y * h + metrics.ascent(), QString::fromStdString(text));
        }
    }
    return image;
}

static void press(xscene::ui::tty::Tty& tty, const std::initializer_list<std::string_view> keys)
{
    for (const std::string_view key: keys)
        tty.handle(*x::term::parse_key(key));
}

static void terminal(xscene::ui::tty::Tty& tty, const x::term::Theme& theme, const std::string& name)
{
    for (const auto &[size, label]: {std::pair{x::term::Size{80, 24}, "small"}, std::pair{x::term::Size{160, 45}, "large"}}) {
        x::term::Grid grid(size);

        (void)tty.draw(grid);
        save(picture_of(grid, theme), "tty-" + name + "-" + label);
    }
}

static void terminal_shots(const x::term::Theme& theme, const x::design::Language language, const std::string& suffix)
{
    {
        xscene::testing::ManagerBench bench;
        xscene::ui::tty::Tty tty(bench.manager, theme, language);

        tty.refresh();
        terminal(tty, theme, "empty" + suffix);
    }
    {
        xscene::testing::ManagerBench bench;

        write_scenes(bench);
        xscene::ui::tty::Tty tty(bench.manager, theme, language);
        tty.refresh();
        terminal(tty, theme, "main" + suffix);
        press(tty, {"end"});
        terminal(tty, theme, "last" + suffix);
        press(tty, {"?"});
        terminal(tty, theme, "help" + suffix);
        press(tty, {"escape", "/", "z", "z", "z"});
        terminal(tty, theme, "search-none" + suffix);
        press(tty, {"escape"});
        press(tty, {"d"});
        terminal(tty, theme, "delete" + suffix);
        press(tty, {"escape", "n", "n", "e", "w"});
        terminal(tty, theme, "new" + suffix);
    }
    {
        xscene::testing::ManagerBench bench;

        bench.manager.create("work");
        bench.write("work", WORK);
        xscene::ui::tty::Tty tty(bench.manager, theme, language);
        tty.refresh();
        terminal(tty, theme, "unapproved" + suffix);
        press(tty, {"enter"});
        terminal(tty, theme, "review" + suffix);
    }
    {
        xscene::testing::ManagerBench bench;

        bench.approved("work", "close_others = true\n\n[[app]]\nid = \"editor\"\n");
        bench.processes.add(40, 1, "browser");
        bench.desktop.kept.insert(bench.desktop.open("browser", 40));
        xscene::ui::tty::Tty tty(bench.manager, theme, language);
        tty.refresh();
        press(tty, {"enter"});
        terminal(tty, theme, "close-question" + suffix);
        press(tty, {"y"});
        terminal(tty, theme, "closing" + suffix);
        press(tty, {"escape"});
        tty.wait();
        terminal(tty, theme, "loaded" + suffix);
    }
}

TEST(Shots, Terminal)
{
    if (folder().isEmpty()) GTEST_SKIP() << "XSCENE_SHOTS is not set";
    xscene::testing::start_application(); // the fonts
    for (const auto &[language, code]: {std::pair{x::design::Language::En, "-en"}, std::pair{x::design::Language::Fr, "-fr"}}) {
        terminal_shots(x::term::dark_theme(), language, std::string("-dark") + code);
        terminal_shots(x::term::light_theme(), language, std::string("-light") + code);
    }
}
