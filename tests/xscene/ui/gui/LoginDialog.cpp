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
##  @file LoginDialog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/ui/gui/LoginDialog.hpp"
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

static QPushButton* button(const QDialog& dialog, const std::string& text)
{
    for (QPushButton* one: dialog.findChildren<QPushButton*>())
        if (one->text() == QString::fromStdString(text)) return one;
    return nullptr;
}

TEST(LoginDialog, EnterCancelsAndOnlyTheClickClosesNow)
{
    start_application();
    xscene::testing::ManagerBench bench;
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::Language::En);
    xscene::ui::gui::LoginDialog dialog(bench.manager, texts, nullptr);
    QPushButton* now = button(dialog, texts.get("gui.login.now"));
    QPushButton* cancel = button(dialog, texts.get("action.cancel"));

    ASSERT_NE(now, nullptr);
    ASSERT_NE(cancel, nullptr);
    EXPECT_FALSE(now->autoDefault());
    EXPECT_TRUE(cancel->isDefault());
    now->click();
    EXPECT_EQ(dialog.result(), QDialog::Accepted);
    cancel->click();
    EXPECT_EQ(dialog.result(), QDialog::Rejected);
}

TEST(LoginDialog, CancelledFromAnotherProcess)
{
    start_application();
    xscene::testing::ManagerBench bench;
    xscene::ui::gui::LoginDialog dialog(bench.manager, xscene::ui::gui::gui_texts(x::design::Language::En), nullptr);

    bench.manager.cancelLogin();
    EXPECT_EQ(dialog.exec(), QDialog::Rejected); // at the next second
}
