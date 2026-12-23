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
##  @file ClosingDialog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/ui/gui/ClosingDialog.hpp"
#include "xscene/ui/gui/texts.hpp"
#include "fakes/ManagerBench.hpp"
#include <gtest/gtest.h>
#include <QApplication>
#include <QPushButton>
#include <string>

// The application of the window tests, started by the first one
static void start_application(void)
{
    static int count = 1;
    static char name[] = "unit_tests";
    static char* arguments[] = {name, nullptr};

    if (QApplication::instance() != nullptr) return;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static QApplication application(count, arguments);
}

static QPushButton* button(const QDialog& dialog, const QString& text)
{
    for (QPushButton* one: dialog.findChildren<QPushButton*>())
        if (one->text() == text) return one;
    return nullptr;
}

TEST(ClosingDialog, ClosesItselfOnceEverythingIsGone)
{
    start_application();
    xscene::testing::ManagerBench bench;

    (void)bench.desktop.open("browser", 40);
    xscene::apply::Closer closer = bench.manager.closer();
    const std::vector<xscene::apply::Target> targets = closer.others({});
    xscene::ui::gui::ClosingDialog dialog(std::move(closer), targets, xscene::ui::gui::gui_texts(x::design::Language::En), nullptr);

    EXPECT_EQ(bench.desktop.closed.size(), 1U);
    EXPECT_EQ(dialog.exec(), QDialog::Accepted);
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(ClosingDialog, KillsOnlyOnForce)
{
    start_application();
    xscene::testing::ManagerBench bench;

    bench.processes.add(40, 1, "browser");
    bench.desktop.kept.insert(bench.desktop.open("browser", 40));
    xscene::apply::Closer closer = bench.manager.closer();
    const std::vector<xscene::apply::Target> targets = closer.others({});
    xscene::ui::gui::ClosingDialog dialog(std::move(closer), targets, xscene::ui::gui::gui_texts(x::design::Language::En), nullptr);

    ASSERT_NE(button(dialog, "Force"), nullptr);
    EXPECT_FALSE(button(dialog, "Force")->autoDefault());
    EXPECT_TRUE(bench.processes.killed.empty());
    button(dialog, "Force")->click();
    EXPECT_EQ(bench.processes.killed, std::vector<long long>{40});
}
