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
#define _Exception
#include <utils/utils.hpp>
#include "xscene/ui/gui/RecordDialog.hpp"
#include "xscene/core/macro/Step.hpp"
#include <x/ui/widgets/basics.hpp>
#include <QTextDocument>
#include <QStringList>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <optional>
#include <QString>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <QFont>

static constexpr int RECORD_WIDTH = 440;
static constexpr std::chrono::milliseconds POLL{20};
static constexpr const char* HINT = "    "; // of a line which is no step: how to store a secret

void xscene::ui::gui::RecordDialog::show_(void)
{
    const std::string key = this->_recorder.concealing() ? "gui.record.hidden" : "gui.record.state";

    this->_state->setText(QString::fromStdString("● REC  " + this->_texts.get(key, {{"count", std::to_string(this->_recorder.size())}, {"key", this->_stopKey}})));
}

void xscene::ui::gui::RecordDialog::poll_(void)
{
    if (!this->_recording.poll(std::chrono::milliseconds{0})) return this->review_();
    this->show_();
}

void xscene::ui::gui::RecordDialog::review_(void)
{
    QString lines;

    this->_timer->stop();
    this->_steps = this->_recorder.finish();
    for (const std::string& step: this->_steps) {
        lines += QString::fromStdString(step) + '\n';
        if (step.starts_with("secret:")) lines += QString::fromStdString(HINT + xscene::macro::secret_hint(step.substr(7), this->_windows)) + '\n';
    }
    this->_state->setText(QString::fromStdString(this->_texts.get(this->_steps.empty() ? "gui.record.nothing" : "gui.record.review")));
    this->_list->setPlainText(lines);
    this->_list->setVisible(!this->_steps.empty());
    this->_password->setVisible(false);
    this->_stop->setVisible(false);
    this->_save->setVisible(!this->_steps.empty());
    this->_cancel->setFocus();
}

void xscene::ui::gui::RecordDialog::save_(void)
{
    // Not toPlainText(): it writes a no-break space of a text to type as a plain space
    QString raw = this->_list->document()->toRawText();
    std::vector<std::string> steps;

    raw.replace(QChar::LineSeparator, QChar::ParagraphSeparator);
    const QStringList lines = raw.split(QChar::ParagraphSeparator, Qt::SkipEmptyParts);

    for (const QString& line: lines) {
        if (line.startsWith(HINT) || line.trimmed().isEmpty()) continue;
        const std::string step = line.toStdString();
        try {
            (void)xscene::macro::parse_step(step);
        } catch (const utils::exception::IException& e) {
            // The dialog stays: the line is corrected or removed
            this->_state->setText(QString::fromStdString(e.info()));
            return;
        }
        steps.push_back(step);
    }
    if (steps.empty()) {
        this->_state->setText(QString::fromStdString(this->_texts.get("gui.record.empty")));
        return;
    }
    this->_steps = std::move(steps);
    this->accept();
}

void xscene::ui::gui::RecordDialog::build_(void)
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QHBoxLayout* buttons = new QHBoxLayout();

    this->_state = x::ui::make_label(QString(), x::ui::Role::Body, this);
    this->_state->setWordWrap(true);
    QFont bold = this->_state->font();
    bold.setBold(true);
    this->_state->setFont(bold);
    this->_warning = x::ui::make_label(x::ui::translate(this->_texts, "gui.record.warning"), x::ui::Role::Muted, this);
    this->_list = new QPlainTextEdit(this);
    this->_list->setObjectName("mono");
    this->_list->setVisible(false);
    this->_password = x::ui::make_button(x::ui::translate(this->_texts, "gui.record.password"), x::ui::ButtonKind::Normal, std::nullopt, this);
    this->_stop = x::ui::make_button(x::ui::translate(this->_texts, "gui.record.stop"), x::ui::ButtonKind::Primary, std::nullopt, this);
    this->_save = x::ui::make_button(x::ui::translate(this->_texts, "gui.record.save"), x::ui::ButtonKind::Primary, std::nullopt, this);
    this->_cancel = x::ui::make_button(x::ui::translate(this->_texts, "action.cancel"), x::ui::ButtonKind::Normal, std::nullopt, this);
    this->_save->setVisible(false);
    // Enter typed here neither stops nor saves
    for (QPushButton* one: {this->_password, this->_stop, this->_save, this->_cancel}) {
        one->setAutoDefault(false);
        one->setDefault(false);
    }
    page->addWidget(this->_state);
    page->addWidget(this->_warning);
    page->addWidget(this->_list);
    buttons->addWidget(this->_password);
    buttons->addStretch(1);
    buttons->addWidget(this->_stop);
    buttons->addWidget(this->_save);
    buttons->addWidget(this->_cancel);
    page->addLayout(buttons);
    (void)QObject::connect(this->_password, &QPushButton::clicked, this, [this](void) {this->_recorder.conceal(); this->show_();});
    (void)QObject::connect(this->_stop, &QPushButton::clicked, this, [this](void) {
        (void)this->_recording.poll(std::chrono::milliseconds{0}); // what was typed just before the click
        this->review_();
    });
    (void)QObject::connect(this->_save, &QPushButton::clicked, this, [this](void) {this->save_();});
    (void)QObject::connect(this->_cancel, &QPushButton::clicked, this, &QDialog::reject);
    this->setWindowTitle("REC - xscene");
    this->setWindowFlag(Qt::WindowStaysOnTopHint);
    this->setMinimumWidth(RECORD_WIDTH);
}

xscene::ui::gui::RecordDialog::RecordDialog(xscene::macro::GlobalRecording& recording, xscene::macro::Recorder& recorder, const x::design::Texts& texts,
    const std::string& stopKey, QWidget* parent, const bool windows)
: QDialog(parent), _recording{recording}, _recorder{recorder}, _texts{texts}, _stopKey{stopKey}, _windows{windows}
{
    this->build_();
    this->_timer = new QTimer(this);
    this->show_();
    (void)QObject::connect(this->_timer, &QTimer::timeout, this, [this](void) {this->poll_();});
    (void)QObject::connect(this, &QDialog::finished, this->_timer, &QTimer::stop);
    this->_timer->start(POLL);
}
