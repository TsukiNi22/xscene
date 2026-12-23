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

_nodiscard int xscene::ui::gui::run_window(xscene::manage::Manager& manager, const std::filesystem::path& lock, const bool background)
{
    // The arguments of xscene are already read: Qt only gets the name
    static char name[] = "xscene";
    static char* arguments[] = {name, nullptr};
    static int count = 1;

    std::error_code ignored;
    (void)std::filesystem::create_directories(lock.parent_path(), ignored);
    x::app::InstanceLock instance(lock);
    const x::design::Texts texts = xscene::ui::gui::gui_texts(x::design::resolve_language("auto"));
    if (!instance.tryLock()) {
        std::cerr << texts.get("gui.running") << std::endl;
        return KO;
    }

    QApplication application(count, arguments);
    QApplication::setApplicationName("xscene");
    QApplication::setDesktopFileName("xscene");
    x::ui::Theme::apply(application, x::design::parse_mode(manager.settings().theme));
    x::ui::install_keyboard(application);

    xscene::ui::gui::MainWindow window(manager, texts);
    const bool tray = window.showTray();
    if (tray) QApplication::setQuitOnLastWindowClosed(false);
    // Without a tray a hidden window could never be reached
    if (!background || !tray) window.show();
    window.offerRestore();
    return QApplication::exec();
}
