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
##  @file AppCatalog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/core/app/AppCatalog.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static void add(const std::filesystem::path& folder, const std::string& id, const std::string& extra = "")
{
    std::filesystem::create_directories(folder);
    std::ofstream(folder / (id + ".desktop")) << "[Desktop Entry]\nType=Application\nName=" << id << "\nExec=" << id << "\n" << extra;
}

TEST(AppCatalog, FoldersOfTheUserComeFirst)
{
    const x::app::Environment environment = [](std::string_view name) -> std::optional<std::string> {
        if (name == "XDG_DATA_DIRS") return "/a::/b";
        return std::nullopt;
    };

    EXPECT_EQ(xscene::app::application_folders(environment, "/home/nobody"), (std::vector<std::filesystem::path>{
        "/home/nobody/.local/share/applications", "/a/applications", "/b/applications",
    }));
}

TEST(AppCatalog, FindByIdCaseIgnored)
{
    const x::testkit::Sandbox sandbox;

    add(sandbox.path("apps"), "org.test.Editor");
    const xscene::app::AppCatalog catalog({sandbox.path("apps")});
    EXPECT_TRUE(catalog.find("org.test.Editor").has_value());
    EXPECT_TRUE(catalog.find("org.test.Editor.desktop").has_value());
    EXPECT_TRUE(catalog.find("org.test.editor").has_value());
    EXPECT_FALSE(catalog.find("editor").has_value());
    EXPECT_FALSE(catalog.find("/usr/bin/editor").has_value());
}

TEST(AppCatalog, TheFirstFolderWinsAndCanHide)
{
    const x::testkit::Sandbox sandbox;

    add(sandbox.path("user"), "a", "Hidden=true\n");
    add(sandbox.path("system"), "a");
    add(sandbox.path("system"), "b");
    const xscene::app::AppCatalog catalog({sandbox.path("user"), sandbox.path("system"), sandbox.path("missing")});
    EXPECT_FALSE(catalog.find("a").has_value());
    ASSERT_EQ(catalog.all().size(), 1U);
    EXPECT_EQ(catalog.all().front().id, "b");
}

TEST(AppCatalog, FindTheEntryOfAWindow)
{
    const x::testkit::Sandbox sandbox;

    add(sandbox.path("apps"), "org.test.Files");
    add(sandbox.path("apps"), "editor", "StartupWMClass=SuperEdit\n");
    const xscene::app::AppCatalog catalog({sandbox.path("apps")});
    EXPECT_EQ(catalog.findWindow("superedit")->id, "editor");
    EXPECT_EQ(catalog.findWindow("files")->id, "org.test.Files");
    EXPECT_FALSE(catalog.findWindow("unknown").has_value());
    EXPECT_FALSE(catalog.findWindow("").has_value());
}
