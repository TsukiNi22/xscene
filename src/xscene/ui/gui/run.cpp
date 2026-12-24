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
##  @file run.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xscene/core/macro/GlobalRecording.hpp"
#include "xscene/ui/gui/ClosingDialog.hpp"
#include "xscene/ui/gui/RecordDialog.hpp"
#include "xscene/ui/gui/LoginDialog.hpp"
#include "xscene/ui/gui/MainWindow.hpp"
#include "xscene/ui/gui/texts.hpp"
#include "xscene/ui/gui/run.hpp"
#include <x/app/service/InstanceLock.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/theme/Theme.hpp>
#include <x/design/colors.hpp>
#include <QApplication>
#include <system_error>
#include <iostream>
#include <vector>

// The arguments of xscene are already read: Qt only gets the name
static char name[] = "xscene";
static char* arguments[] = {name, nullptr};
static int count = 1;

static void setup_application(QApplication& application, const xscene::manage::Manager& manager)
{
    QApplication::setApplicationName("xscene");
    QApplication::setDesktopFileName("xscene");
    x::ui::Theme::apply(application, x::design::parse_mode(manager.settings().theme));
    x::ui::install_keyboard(application);
}

_nodiscard int xscene::ui::gui::run_window(xscene::manage::Manager& manager, const std::filesystem::path& lock, const bool background)
{
    std::error_code ignored;
    (void)std::filesystem::create_directories(lock.parent_path(), ignored);
    x::app::InstanceLock instance(lock);
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::resolve_language("auto"));
    if (!instance.tryLock()) {
        std::cerr << texts.get("gui.running") << std::endl;
        return KO;
    }

    QApplication application(count, arguments);
    setup_application(application, manager);

    xscene::ui::gui::MainWindow window(manager, texts);
    const bool tray = window.showTray();
    if (tray) QApplication::setQuitOnLastWindowClosed(false);
    // Without a tray a hidden window could never be reached
    if (!background || !tray) window.show();
    window.offerRestore();
    return QApplication::exec();
}

_nodiscard int xscene::ui::gui::run_login(xscene::manage::Manager& manager)
{
    if (manager.settings().loginClose.empty()) return OK;
    QApplication application(count, arguments);
    setup_application(application, manager);
    // Two popups one after the other: the end of the first is not the end of the program
    QApplication::setQuitOnLastWindowClosed(false);

    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::resolve_language("auto"));
    xscene::ui::gui::LoginDialog countdown(manager, texts, nullptr);
    if (countdown.exec() != QDialog::Accepted) return OK;
    const std::vector<xscene::apply::Target> targets = manager.loginTargets();
    if (targets.empty()) return OK;
    xscene::ui::gui::ClosingDialog closing(manager.closer(), targets, texts, nullptr);
    (void)closing.exec(); // forced only by a click in it
    return OK;
}

_nodiscard int xscene::ui::gui::run_record(xscene::manage::Manager& manager, xscene::system::ICapture& capture, xscene::system::IDesktop& desktop,
    const std::string& scene, const std::string& macro, const std::string& after)
{
    QApplication application(count, arguments);
    setup_application(application, manager);

    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::resolve_language("auto"));
    const std::string stop = manager.settings().stopKey;
    xscene::macro::Recorder recorder(scene + "." + macro);
    xscene::macro::GlobalRecording recording(capture, desktop, recorder, stop);
    xscene::ui::gui::RecordDialog dialog(recording, recorder, texts, stop, nullptr, manager.options().windows);
    if (dialog.exec() != QDialog::Accepted) return KO;
    manager.saveMacro(scene, {macro, after, dialog.steps()});
    std::cout << "saved: " << manager.file(scene).string() << std::endl;
    return OK;
}
