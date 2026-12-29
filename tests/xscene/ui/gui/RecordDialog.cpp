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
##  @file RecordDialog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/RecordDialog.hpp"
#include "xscene/ui/gui/texts.hpp"
#include "fakes/Application.hpp"
#include "fakes/Fakes.hpp"
#include <QPlainTextEdit>
#include <gtest/gtest.h>
#include <QPushButton>
#include <QLabel>
#include <string>
#include <vector>

static QPushButton* button(const QDialog& dialog, const std::string& text)
{
    for (QPushButton* one: dialog.findChildren<QPushButton*>())
        if (one->text() == QString::fromStdString(text)) return one;
    return nullptr;
}

// A label of the dialog shows this text
static bool shows(const QDialog& dialog, const std::string& text)
{
    for (const QLabel* label: dialog.findChildren<QLabel*>())
        if (label->isVisible() && label->text() == QString::fromStdString(text)) return true;
    return false;
}

TEST(RecordDialog, APasswordIsLeftOutAndTheStepsAreReviewed)
{
    xscene::testing::start_application();
    xscene::testing::FakeCapture capture;
    xscene::testing::FakeDesktop desktop;
    xscene::macro::Recorder recorder("work.open");
    xscene::macro::GlobalRecording recording(capture, desktop, recorder, "ctrl+alt+end");
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::Language::En);
    xscene::ui::gui::RecordDialog dialog(recording, recorder, texts, "ctrl+alt+end", nullptr);
    QPushButton* password = button(dialog, texts.get("gui.record.password"));
    QPushButton* stop = button(dialog, texts.get("gui.record.stop"));
    QPushButton* save = button(dialog, texts.get("gui.record.save"));

    ASSERT_NE(password, nullptr);
    ASSERT_NE(stop, nullptr);
    ASSERT_NE(save, nullptr);
    EXPECT_FALSE(save->autoDefault());
    EXPECT_TRUE(save->isHidden());
    password->click();
    capture.keys = {{"KeyS", "s"}, {"Enter", ""}};
    stop->click();
    EXPECT_FALSE(save->isHidden());
    EXPECT_EQ(dialog.steps(), (std::vector<std::string>{"secret:work.open.password1", "enter"}));
    save->click();
    EXPECT_EQ(dialog.result(), QDialog::Accepted);
}

TEST(RecordDialog, TheStepsAreEditedBeforeTheyAreSaved)
{
    xscene::testing::start_application();
    xscene::testing::FakeCapture capture;
    xscene::testing::FakeDesktop desktop;
    xscene::macro::Recorder recorder("work.open");
    xscene::macro::GlobalRecording recording(capture, desktop, recorder, "ctrl+alt+end");
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::Language::En);
    xscene::ui::gui::RecordDialog dialog(recording, recorder, texts, "ctrl+alt+end", nullptr);
    QPushButton* stop = button(dialog, texts.get("gui.record.stop"));
    QPushButton* save = button(dialog, texts.get("gui.record.save"));
    QPlainTextEdit* list = dialog.findChild<QPlainTextEdit*>();

    ASSERT_NE(stop, nullptr);
    ASSERT_NE(save, nullptr);
    ASSERT_NE(list, nullptr);
    dialog.show();
    // Said while recording: what is typed elsewhere is kept
    EXPECT_TRUE(shows(dialog, texts.get("gui.record.warning")));
    capture.keys = {{"KeyS", "s"}, {"Enter", ""}};
    stop->click();
    EXPECT_FALSE(list->isReadOnly());
    EXPECT_TRUE(shows(dialog, texts.get("gui.record.warning"))); // and with the review
    list->setPlainText("wait:soon\nenter\n");
    save->click();
    EXPECT_NE(dialog.result(), QDialog::Accepted); // a step which is not understood
    list->setPlainText("\n");
    save->click();
    EXPECT_NE(dialog.result(), QDialog::Accepted); // nothing left
    list->setPlainText("secret:work.open.password1\n    secret-tool store --label=xscene xscene work.open.password1\nenter\n");
    save->click();
    EXPECT_EQ(dialog.result(), QDialog::Accepted);
    EXPECT_EQ(dialog.steps(), (std::vector<std::string>{"secret:work.open.password1", "enter"}));
}

// No-break spaces, accents, the euro sign and characters outside the first plane are saved as typed
TEST(RecordDialog, AReviewedTextIsSavedCharacterForCharacter)
{
    xscene::testing::start_application();
    xscene::testing::FakeCapture capture;
    xscene::testing::FakeDesktop desktop;
    xscene::macro::Recorder recorder("work.open");
    xscene::macro::GlobalRecording recording(capture, desktop, recorder, "ctrl+alt+end");
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::Language::En);
    xscene::ui::gui::RecordDialog dialog(recording, recorder, texts, "ctrl+alt+end", nullptr);
    QPushButton* stop = button(dialog, texts.get("gui.record.stop"));
    QPushButton* save = button(dialog, texts.get("gui.record.save"));
    QPlainTextEdit* list = dialog.findChild<QPlainTextEdit*>();
    const std::string text = "text:12\u00a0000\u202f\u20ac \u00e9 e\u0301 \U0001F468\u200d\U0001F469 ";

    ASSERT_NE(stop, nullptr);
    ASSERT_NE(save, nullptr);
    ASSERT_NE(list, nullptr);
    capture.keys = {{"KeyS", "s"}};
    stop->click();
    list->setPlainText(QString::fromStdString(text + "\nenter\n"));
    save->click();
    EXPECT_EQ(dialog.result(), QDialog::Accepted);
    EXPECT_EQ(dialog.steps(), (std::vector<std::string>{text, "enter"}));
}
