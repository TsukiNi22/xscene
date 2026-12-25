/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Application.cpp

File Description:
##  The application of the window tests
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "fakes/Application.hpp"
#include <gtest/gtest.h>
#include <QApplication>
#include <memory>

static std::unique_ptr<QApplication> application;

// Destroyed when the tests end: left to the exit, it would clean the caches of Qt already destroyed there
class Closing: public testing::Environment {
    public:
        //----------------------------------------------------------------//
        /* FUNCTION */
        void TearDown(void) override {application.reset();};
};

_unused static const testing::Environment* const closing = testing::AddGlobalTestEnvironment(new Closing);

//----------------------------------------------------------------//
/* FUNCTION */
void xscene::testing::start_application(void)
{
    static int count = 1;
    static char name[] = "unit_tests";
    static char* arguments[] = {name, nullptr};

    if (QApplication::instance() != nullptr) return;
    qputenv("QT_QPA_PLATFORM", "offscreen");
    application = std::make_unique<QApplication>(count, arguments);
}
