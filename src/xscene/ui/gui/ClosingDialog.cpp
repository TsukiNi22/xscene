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

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/ClosingDialog.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <optional>
#include <utility>
#include <QString>
#include <chrono>
#include <string>
#include <QFont>

static constexpr int CLOSING_WIDTH = 480;
static constexpr std::chrono::milliseconds LOOK{300}; // between two looks at what is open

void xscene::ui::gui::ClosingDialog::show_(void)
{
    QString list;

    for (const xscene::apply::Target& target: this->_left)
        list += QString::fromStdString(xscene::apply::describe_target(target) + "    " + this->_texts.get("gui.closing.waiting")) + u'\n';
    this->_summary->setText(QString::fromStdString(this->_texts.get("gui.closing.left", {
        {"closed", std::to_string(this->_asked - this->_left.size())}, {"open", std::to_string(this->_left.size())},
    })));
    this->_list->setText(list);
    if (!this->_left.empty()) return;
    this->_timer->stop();
    this->accept();
}

void xscene::ui::gui::ClosingDialog::force_(void)
{
    this->_left = this->_closer.force(this->_left);
    this->show_();
}

void xscene::ui::gui::ClosingDialog::build_(void)
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* buttons = new QHBoxLayout();
    QPushButton* force = x::ui::make_button(x::ui::translate(this->_texts, "gui.force"), x::ui::ButtonKind::Danger, std::nullopt, this);
    QPushButton* cancel = x::ui::make_button(x::ui::translate(this->_texts, "action.cancel"), x::ui::ButtonKind::Normal, std::nullopt, this);

    this->setWindowTitle(QString::fromStdString(this->_texts.get("gui.closing", {{"count", std::to_string(this->_asked)}})));
    this->_summary = x::ui::make_label(QString(), x::ui::Role::Body, this);
    QFont bold = this->_summary->font();
    bold.setBold(true);
    this->_summary->setFont(bold);
    this->_list = x::ui::make_label(QString(), x::ui::Role::Muted, this);
    this->_list->setTextFormat(Qt::PlainText); // a window title is never read as markup
    this->_list->setWordWrap(true);
    page->addWidget(this->_summary);
    page->addWidget(this->_list);
    buttons->addStretch(1);
    buttons->addWidget(force);
    buttons->addWidget(cancel);
    page->addLayout(buttons);
    // Enter must not kill anything
    force->setAutoDefault(false);
    cancel->setDefault(true);
    cancel->setFocus();
    (void)QObject::connect(force, &QPushButton::clicked, this, [this](void) {this->force_();});
    (void)QObject::connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    this->setMinimumWidth(CLOSING_WIDTH);
}

xscene::ui::gui::ClosingDialog::ClosingDialog(xscene::apply::Closer closer, const std::vector<xscene::apply::Target>& targets, const x::design::Texts& texts, QWidget* parent)
: QDialog(parent), _closer{std::move(closer)}, _left{targets}, _asked{targets.size()}, _texts{texts}
{
    this->build_();
    this->_closer.ask(this->_left);
    this->_timer = new QTimer(this);
    (void)QObject::connect(this->_timer, &QTimer::timeout, this, [this](void) {
        this->_left = this->_closer.remaining(this->_left);
        this->show_();
    });
    this->_timer->start(LOOK);
    this->show_(); // never accepts here: there is at least one target
}
