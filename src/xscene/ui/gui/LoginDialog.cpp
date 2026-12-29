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

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/ui/gui/LoginDialog.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <optional>
#include <QString>
#include <QTimer>
#include <chrono>
#include <string>
#include <QFont>

static constexpr int LOGIN_WIDTH = 420;
static constexpr std::chrono::milliseconds SECOND{1000};

void xscene::ui::gui::LoginDialog::show_(void)
{
    this->_summary->setText(QString::fromStdString(this->_texts.get("gui.login.countdown", {{"count", std::to_string(this->_left)}})));
}

void xscene::ui::gui::LoginDialog::tick_(void)
{
    if (this->_manager.loginCancelled()) return this->reject();
    if (--this->_left <= 0) return this->accept();
    this->show_();
}

void xscene::ui::gui::LoginDialog::build_(void)
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* buttons = new QHBoxLayout();
    QPushButton* now = x::ui::make_button(x::ui::translate(this->_texts, "gui.login.now"), x::ui::ButtonKind::Danger, std::nullopt, this);
    QPushButton* cancel = x::ui::make_button(x::ui::translate(this->_texts, "action.cancel"), x::ui::ButtonKind::Normal, std::nullopt, this);
    std::string names;

    for (const std::string& name: this->_manager.settings().loginClose)
        names += (names.empty() ? "" : ", ") + name;
    this->setWindowTitle(QString::fromStdString(this->_texts.get("gui.login.title")));
    this->_summary = x::ui::make_label(QString(), x::ui::Role::Body, this);
    QFont bold = this->_summary->font();
    bold.setBold(true);
    this->_summary->setFont(bold);
    QLabel* rules = x::ui::make_label(QString::fromStdString(this->_texts.get("gui.login.rules", {{"names", names}})), x::ui::Role::Muted, this);
    rules->setTextFormat(Qt::PlainText); // a name of the settings is never read as markup
    rules->setWordWrap(true);
    page->addWidget(this->_summary);
    page->addWidget(rules);
    buttons->addStretch(1);
    buttons->addWidget(now);
    buttons->addWidget(cancel);
    page->addLayout(buttons);
    // Enter must not close anything
    now->setAutoDefault(false);
    cancel->setDefault(true);
    cancel->setFocus();
    (void)QObject::connect(now, &QPushButton::clicked, this, &QDialog::accept);
    (void)QObject::connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    this->setMinimumWidth(LOGIN_WIDTH);
}

xscene::ui::gui::LoginDialog::LoginDialog(xscene::manage::Manager& manager, const x::design::Texts& texts, QWidget* parent)
: QDialog(parent), _manager{manager}, _texts{texts}, _left{manager.settings().loginDelay}
{
    QTimer* timer = new QTimer(this);

    this->build_();
    this->_manager.armLogin();
    this->show_();
    (void)QObject::connect(timer, &QTimer::timeout, this, [this](void) {this->tick_();});
    timer->start(SECOND);
}
