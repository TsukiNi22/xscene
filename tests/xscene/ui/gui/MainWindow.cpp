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
#include <string>

static QString details(const xscene::ui::gui::MainWindow& window)
{
    return window.findChild<QPlainTextEdit*>()->toPlainText();
}

TEST(MainWindow, NoSceneSaysHowToMakeOne)
{
    xscene::testing::start_application();
    xscene::testing::ManagerBench bench;
    const xscene::ui::gui::MainWindow window(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En));

    EXPECT_TRUE(window.chosen().empty());
    EXPECT_TRUE(details(window).startsWith("No scene yet"));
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
