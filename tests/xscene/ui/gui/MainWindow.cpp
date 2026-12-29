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

#include "xscene/ui/gui/MainWindow.hpp"
#include "xscene/ui/gui/texts.hpp"
#include "fakes/ManagerBench.hpp"
#include "fakes/Application.hpp"
#include <QPlainTextEdit>
#include <gtest/gtest.h>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <string>

static QString details(const xscene::ui::gui::MainWindow& window)
{
    return window.findChild<QPlainTextEdit*>()->toPlainText();
}

// A text of a label or a button of the window that is not hidden
static bool shows(const xscene::ui::gui::MainWindow& window, const QString& text)
{
    for (const QWidget* widget: window.findChildren<QWidget*>()) {
        const QLabel* label = qobject_cast<const QLabel*>(widget);
        const QPushButton* button = qobject_cast<const QPushButton*>(widget);
        const QString own = label != nullptr ? label->text() : (button != nullptr ? button->text() : QString());
        if (own.startsWith(text) && widget->isVisibleTo(&window)) return true;
    }
    return false;
}

TEST(MainWindow, NoSceneSaysHowToMakeOne)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_TRUE(window.chosen().empty());
    EXPECT_TRUE(shows(window, "No scene yet"));
    EXPECT_TRUE(shows(window, "Snapshot what is open")); // a first action is offered
    EXPECT_TRUE(window.findChild<QPlainTextEdit*>()->parentWidget()->isHidden()); // no empty box
}

TEST(MainWindow, TheScenesAreListedWithWhatTheyDo)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work");
    bench.manager.create("zen");
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_EQ(window.findChild<QListWidget*>()->count(), 2);
    EXPECT_EQ(window.chosen(), "work");
    EXPECT_TRUE(details(window).contains("app editor"));
    EXPECT_TRUE(bench.launcher.started.empty()); // showing runs nothing
}

TEST(MainWindow, AnInvalidSceneStaysListed)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work", "nothing = \n");
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_EQ(window.chosen(), "work");
    EXPECT_FALSE(details(window).isEmpty());
}

TEST(MainWindow, TheSearchKeepsOnlyTheMatchingScenes)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.manager.create("zen");
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));
    QLineEdit* search = window.findChild<QLineEdit*>();

    search->setText("ZE");
    EXPECT_EQ(window.chosen(), "zen");
    search->setText("nothing like it");
    EXPECT_TRUE(window.chosen().empty());
    EXPECT_TRUE(shows(window, "No scene matches"));
    EXPECT_FALSE(shows(window, "Snapshot what is open")); // there are scenes
    search->clear();
    EXPECT_FALSE(window.chosen().empty());
}

TEST(MainWindow, AFrenchWindowDescribesTheSceneInFrench)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work");
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::Fr));

    EXPECT_TRUE(details(window).contains("application editor"));
}
