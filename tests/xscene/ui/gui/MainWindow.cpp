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
#include <QPlainTextEdit>
#include <gtest/gtest.h>
#include <QApplication>
#include <QListWidget>
#include <string>

// One application for the whole run, drawn nowhere
static void start_application(void)
{
    static int count = 1;
    static char name[] = "unit_tests";
    static char* arguments[] = {name, nullptr};

    if (QApplication::instance() != nullptr) return;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static QApplication application(count, arguments);
}

static QString details(const xscene::ui::gui::MainWindow& window)
{
    return window.findChild<QPlainTextEdit*>()->toPlainText();
}

TEST(MainWindow, NoSceneSaysHowToMakeOne)
{
    start_application();
    xscene::testing::ManagerBench bench;
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_TRUE(window.chosen().empty());
    EXPECT_TRUE(details(window).startsWith("No scene yet"));
}

TEST(MainWindow, TheScenesAreListedWithWhatTheyDo)
{
    start_application();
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
    start_application();
    xscene::testing::ManagerBench bench;

    bench.manager.create("work");
    bench.write("work", "nothing = \n");
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_EQ(window.chosen(), "work");
    EXPECT_FALSE(details(window).isEmpty());
}
