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
##  @file review.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/review.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QPlainTextEdit>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDialog>
#include <QString>
#include <string>

static constexpr int REVIEW_WIDTH = 640;
static constexpr int REVIEW_HEIGHT = 420;

_nodiscard bool xscene::ui::gui::ask_approval(QWidget* parent, const x::design::Texts& texts, const xscene::manage::Review& review)
{
    QDialog dialog(parent);
    QVBoxLayout* page = new QVBoxLayout(&dialog);
    QPlainTextEdit* shown = new QPlainTextEdit(&dialog);
    QHBoxLayout* buttons = new QHBoxLayout();
    QPushButton* cancel = x::ui::make_button(x::ui::translate(texts, "action.cancel"), x::ui::ButtonKind::Normal, std::nullopt, &dialog);
    QPushButton* approve = x::ui::make_button(x::ui::translate(texts, "gui.approve"), x::ui::ButtonKind::Primary, std::nullopt, &dialog);
    QString content;

    for (const std::string& line: review.lines)
        content += QString::fromStdString(line) + u'\n';
    shown->setObjectName("mono");
    shown->setPlainText(content);
    shown->setReadOnly(true);
    dialog.setWindowTitle(QString::fromStdString(texts.get("gui.review.title", {{"name", review.name}})));
    page->addWidget(x::ui::make_label(x::ui::translate(texts, review.changed ? "gui.review.changed" : "gui.review.new"), x::ui::Role::Muted, &dialog));
    page->addWidget(shown, 1);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(approve);
    page->addLayout(buttons);
    (void)QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    (void)QObject::connect(approve, &QPushButton::clicked, &dialog, &QDialog::accept);
    cancel->setDefault(true);
    cancel->setFocus();
    dialog.resize(REVIEW_WIDTH, REVIEW_HEIGHT);
    return dialog.exec() == QDialog::Accepted;
}
