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
##  @file resolve.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/app/resolve.hpp"
#include "fakes/Fakes.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

static void add(const std::filesystem::path& folder, const std::string& id, const std::string& exec)
{
    std::filesystem::create_directories(folder);
    std::ofstream(folder / (id + ".desktop")) << "[Desktop Entry]\nType=Application\nName=" << id << "\nExec=" << exec << "\nStartupWMClass=Wm\n";
}

TEST(Resolve, ADesktopEntryGivesItsCommandAndItsNames)
{
    const x::testkit::Sandbox sandbox;
    xscene::testing::FakeLauncher launcher;
    xscene::scene::App app;

    add(sandbox.path("apps"), "org.test.Editor", "editor %F");
    launcher.programs = {"editor"};
    app.id = "org.test.Editor";
    app.files = {"notes.txt"};
    app.args = {"--new-window"};
    const xscene::app::AppPlan plan = xscene::app::plan_app(app, xscene::app::AppCatalog({sandbox.path("apps")}), launcher, "/home/nobody");

    EXPECT_TRUE(plan.error.empty());
    ASSERT_EQ(plan.launches.size(), 1U);
    EXPECT_EQ(plan.launches[0].argv, (std::vector<std::string>{"editor", xscene::testing::native("/home/nobody/notes.txt"), "--new-window"}));
    EXPECT_EQ(plan.launches[0].folder, "/home/nobody");
    EXPECT_EQ(plan.names, (std::vector<std::string>{"org.test.Editor", "Wm", "editor"}));
}

TEST(Resolve, AProgramWithoutEntry)
{
    xscene::testing::FakeLauncher launcher;
    xscene::scene::App app;

    launcher.programs = {"htop"};
    app.id = "htop";
    app.cwd = "/srv";
    const xscene::app::AppPlan plan = xscene::app::plan_app(app, xscene::app::AppCatalog({}), launcher, "/home/nobody");

    EXPECT_EQ(plan.launches.at(0).argv, std::vector<std::string>{"htop"});
    EXPECT_EQ(plan.launches.at(0).folder, xscene::testing::native("/srv"));
}

TEST(Resolve, AWrapperIsNotTheNameOfTheWindow)
{
    const x::testkit::Sandbox sandbox;
    xscene::testing::FakeLauncher launcher;
    xscene::scene::App app;

    add(sandbox.path("apps"), "org.test.App", "flatpak run org.test.App");
    launcher.programs = {"flatpak"};
    app.id = "org.test.App";
    const xscene::app::AppPlan plan = xscene::app::plan_app(app, xscene::app::AppCatalog({sandbox.path("apps")}), launcher, "/home/nobody");

    EXPECT_EQ(std::ranges::find(plan.names, "flatpak"), plan.names.end());
}

TEST(Resolve, NotInstalled)
{
    const xscene::testing::FakeLauncher launcher;
    xscene::scene::App app;

    app.id = "ghost";
    const xscene::app::AppPlan plan = xscene::app::plan_app(app, xscene::app::AppCatalog({}), launcher, "/home/nobody");
    EXPECT_EQ(plan.error, "not installed");
    EXPECT_TRUE(plan.launches.empty());
}
