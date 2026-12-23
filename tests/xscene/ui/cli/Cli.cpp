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
##  @file Cli.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "fakes/ManagerBench.hpp"
#include "xscene/ui/cli/Cli.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

// Commands typed at a fake terminal
struct CliBench: xscene::testing::ManagerBench {
    std::istringstream in;
    std::ostringstream out;
    std::ostringstream errors;
    bool interactive = false;

    int run(const std::string& command, const std::string& target = "", const std::string& answer = "")
    {
        xscene::ui::cli::Request request;

        request.command = command;
        if (!target.empty()) request.targets = {target};
        return this->ask(request, answer);
    }

    int ask(const xscene::ui::cli::Request& request, const std::string& answer = "")
    {
        this->in.clear();
        this->in.str(answer);
        this->out.str("");
        this->errors.str("");
        xscene::ui::cli::Cli cli(this->manager, {this->in, this->out, this->errors, this->interactive});
        return cli.run(request);
    }
};

static bool holds(const std::ostringstream& stream, const std::string& text)
{
    return stream.str().find(text) != std::string::npos;
}

static constexpr const char* CLOSING_SCENE = "close_others = true\n\n[[app]]\nid = \"editor\"\n";

TEST(Cli, TheOtherApplicationsAreClosedOnlyOnYes)
{
    CliBench bench;

    bench.approved("work", CLOSING_SCENE);
    (void)bench.desktop.open("browser", 40);
    EXPECT_EQ(bench.run("load", "work"), 0); // not a terminal: not asked, left open
    EXPECT_TRUE(holds(bench.errors, "left open"));
    EXPECT_TRUE(bench.desktop.closed.empty());

    bench.interactive = true;
    EXPECT_EQ(bench.run("load", "work", "n\n"), 0);
    EXPECT_TRUE(bench.desktop.closed.empty());
    EXPECT_EQ(bench.run("load", "work", "y\n"), 0);
    EXPECT_EQ(bench.desktop.closed.size(), 1U);
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Cli, ADryRunOnlySaysWhatItWouldClose)
{
    CliBench bench;
    xscene::ui::cli::Request request;

    bench.approved("work", CLOSING_SCENE);
    (void)bench.desktop.open("browser", 40);
    request.command = "load";
    request.targets = {"work"};
    request.dryRun = true;
    EXPECT_EQ(bench.ask(request), 0);
    EXPECT_TRUE(holds(bench.out, "would ask to close: browser"));
    EXPECT_TRUE(bench.desktop.closed.empty());
}

TEST(Cli, ForcingHasItsOwnQuestion)
{
    CliBench bench;

    bench.approved("work", CLOSING_SCENE);
    bench.desktop.kept.insert(bench.desktop.open("browser", 40));
    bench.processes.add(40, 1, "browser");
    bench.interactive = true;
    EXPECT_EQ(bench.run("load", "work", "y\nn\n"), 0);
    EXPECT_TRUE(holds(bench.out, "Still open"));
    EXPECT_TRUE(bench.processes.killed.empty());
    (void)bench.run("load", "work", "y\ny\n");
    EXPECT_EQ(bench.processes.killed, std::vector<long long>{40});
}

TEST(Cli, CloseIsAboutWhatTheSceneOpened)
{
    CliBench bench;

    bench.approved("work");
    bench.opening();
    (void)bench.desktop.open("browser", 40);
    EXPECT_NE(bench.run("close", "missing"), 0);
    EXPECT_EQ(bench.run("load", "work"), 0);
    EXPECT_NE(bench.run("close", "work"), 0); // not agreed
    EXPECT_TRUE(bench.desktop.closed.empty());

    bench.interactive = true;
    EXPECT_EQ(bench.run("close", "work", "y\n"), 0);
    EXPECT_EQ(bench.desktop.closed.size(), 1U);
    EXPECT_EQ(bench.desktop.windows.size(), 1U);
    EXPECT_EQ(bench.run("close", "work"), 0);
    EXPECT_TRUE(holds(bench.out, "nothing of 'work' to close"));
}

TEST(Cli, RestoreAsksAndThenForgets)
{
    CliBench bench;

    EXPECT_EQ(bench.run("restore"), 0);
    EXPECT_TRUE(holds(bench.out, "nothing to restore"));
    (void)bench.desktop.open("editor", 20);
    (void)bench.manager.saveSession();
    bench.processes.booted = "second";
    bench.desktop.windows.clear();
    bench.interactive = true;
    EXPECT_NE(bench.run("restore", "", "n\n"), 0);
    EXPECT_TRUE(bench.launcher.started.empty());
    EXPECT_EQ(bench.run("restore", "", "y\n"), 0);
    EXPECT_EQ(bench.launcher.started.size(), 1U);
    EXPECT_EQ(bench.run("restore"), 0);
    EXPECT_TRUE(holds(bench.out, "nothing to restore"));
}

TEST(Cli, NewThenList)
{
    CliBench bench;

    EXPECT_EQ(bench.run("list"), 0);
    EXPECT_TRUE(holds(bench.errors, "no scene yet"));
    EXPECT_EQ(bench.run("new", "work"), 0);
    EXPECT_TRUE(holds(bench.out, "created: "));
    EXPECT_EQ(bench.run("list"), 0);
    EXPECT_EQ(bench.out.str(), "work\n");
}

TEST(Cli, AChangedSceneIsNotLoadedWithoutSomebodyToAsk)
{
    CliBench bench;

    (void)bench.run("new", "work");
    bench.write("work");
    EXPECT_NE(bench.run("load", "work", "y\n"), 0);
    EXPECT_TRUE(holds(bench.errors, "not approved"));
    EXPECT_TRUE(bench.launcher.started.empty());
}

TEST(Cli, AChangedSceneIsShownThenAsked)
{
    CliBench bench;

    (void)bench.run("new", "work");
    bench.write("work");
    bench.interactive = true;
    EXPECT_NE(bench.run("load", "work", "n\n"), 0);
    EXPECT_TRUE(bench.launcher.started.empty());

    EXPECT_EQ(bench.run("load", "work", "y\n"), 0);
    EXPECT_TRUE(holds(bench.out, "changed since it was approved"));
    EXPECT_TRUE(holds(bench.out, "app editor"));
    EXPECT_EQ(bench.launcher.started.size(), 1U);
    EXPECT_EQ(bench.run("trust", "work"), 0);
    EXPECT_TRUE(holds(bench.out, "already approved"));
}

TEST(Cli, JsonNeverAsks)
{
    CliBench bench;
    xscene::ui::cli::Request request;

    (void)bench.run("new", "work");
    bench.write("work");
    bench.interactive = true;
    request.command = "load";
    request.targets = {"work"};
    request.common.json = true;
    EXPECT_NE(bench.ask(request, "y\n"), 0);
    EXPECT_TRUE(bench.out.str().empty());

    request.dryRun = true;
    EXPECT_EQ(bench.ask(request), 0);
    EXPECT_TRUE(holds(bench.out, "planned"));
    EXPECT_TRUE(bench.launcher.started.empty());
}

TEST(Cli, RemoveIsAskedFirst)
{
    CliBench bench;

    (void)bench.run("new", "work");
    EXPECT_NE(bench.run("remove", "work", "y\n"), 0); // nobody to ask
    bench.interactive = true;
    EXPECT_NE(bench.run("remove", "work", "\n"), 0);
    EXPECT_TRUE(bench.manager.contains("work"));
    EXPECT_EQ(bench.run("remove", "work", "yes\n"), 0);
    EXPECT_FALSE(bench.manager.contains("work"));
    EXPECT_NE(bench.run("remove", "work"), 0);
    EXPECT_TRUE(holds(bench.errors, "no such scene"));
}

TEST(Cli, ImportShowsBeforeItAdds)
{
    CliBench bench;
    const std::string file = bench.sandbox.path("shared.toml").string();

    std::ofstream(file) << "[[terminal]]\nrun = [\"echo hello\"]\n";
    EXPECT_NE(bench.run("import", file), 0);
    EXPECT_TRUE(holds(bench.out, "echo hello"));
    EXPECT_FALSE(bench.manager.contains("shared"));

    bench.interactive = true;
    EXPECT_EQ(bench.run("import", file, "y\n"), 0);
    EXPECT_TRUE(holds(bench.out, "added: shared"));
    EXPECT_TRUE(bench.manager.contains("shared"));
    EXPECT_TRUE(bench.launcher.started.empty());
}

TEST(Cli, SnapshotAsksBeforeItReplaces)
{
    CliBench bench;
    xscene::ui::cli::Request request;

    bench.desktop.open("editor", 20);
    EXPECT_EQ(bench.run("snapshot", "now"), 0);
    EXPECT_TRUE(holds(bench.out, "saved: "));
    EXPECT_NE(bench.run("snapshot", "now"), 0);
    EXPECT_TRUE(holds(bench.errors, "kept: now"));

    bench.interactive = true;
    EXPECT_NE(bench.run("snapshot", "now", "n\n"), 0);
    EXPECT_EQ(bench.run("snapshot", "now", "y\n"), 0);

    request.command = "snapshot";
    request.targets = {"other"};
    request.dryRun = true;
    EXPECT_EQ(bench.ask(request), 0);
    EXPECT_FALSE(bench.manager.contains("other"));
    EXPECT_TRUE(holds(bench.out, "app editor"));
}

TEST(Cli, StartupEntriesAreDisabledAndPutBack)
{
    CliBench bench;
    xscene::ui::cli::Request request;

    std::filesystem::create_directories(bench.sandbox.path("system"));
    std::ofstream(bench.sandbox.path("system/sync.desktop")) << "[Desktop Entry]\nType=Application\nName=Sync\nExec=sync\n";
    EXPECT_EQ(bench.run("startup"), 0);
    EXPECT_TRUE(holds(bench.out, "on   sync"));

    request.command = "startup";
    request.targets = {"disable", "sync"};
    EXPECT_EQ(bench.ask(request), 0);
    EXPECT_EQ(bench.run("startup"), 0);
    EXPECT_TRUE(holds(bench.out, "disabled by xscene"));
    EXPECT_EQ(bench.run("startup", "restore"), 0);
    EXPECT_TRUE(holds(bench.out, "put back: sync"));
    EXPECT_THROW((void)bench.run("startup", "erase"), utils::exception::IException);
    EXPECT_THROW((void)bench.run("startup", "disable"), utils::exception::IException);
}

TEST(Cli, TheLoginRulesCloseWithoutForcing)
{
    CliBench bench;
    xscene::ui::cli::Request request;
    xscene::settings::Settings settings;

    EXPECT_EQ(bench.run("login"), 0);
    EXPECT_TRUE(holds(bench.out, "nothing to close"));
    EXPECT_EQ(bench.run("login", "cancel"), 0);

    (void)bench.desktop.open("browser", 40);
    settings.loginClose = {"browser"};
    xscene::settings::save_settings(bench.sandbox.path("config/settings.toml"), settings);
    request.command = "login";
    request.dryRun = true;
    EXPECT_EQ(bench.ask(request), 0);
    EXPECT_TRUE(bench.desktop.closed.empty());

    EXPECT_EQ(bench.run("login"), 0);
    EXPECT_EQ(bench.desktop.closed.size(), 1U);
    EXPECT_TRUE(bench.processes.killed.empty());
}

TEST(Cli, ARecordingIsSavedOnlyOnceAgreed)
{
    CliBench bench;
    const xscene::scene::Macro macro{"open", "app:editor", {"text:ssh host", "enter", "secret:work.open.password1", "enter"}};
    const auto keep = [&bench, &macro](const std::string& answer) { // xstyle: ignore CPP-AUTO (a lambda)
        bench.in.clear();
        bench.in.str(answer);
        bench.out.str("");
        bench.errors.str("");
        xscene::ui::cli::Cli cli(bench.manager, {bench.in, bench.out, bench.errors, true});
        return cli.keep("work", macro);
    };

    bench.approved("work");
    EXPECT_NE(keep("n\n"), 0);
    EXPECT_TRUE(bench.manager.scene("work").macros.empty());
    EXPECT_EQ(keep("y\n"), 0);
    EXPECT_TRUE(holds(bench.out, "text:ssh host"));
    EXPECT_TRUE(holds(bench.out, "secret-tool store --label=xscene xscene work.open.password1"));
    EXPECT_EQ(bench.manager.scene("work").macros.size(), 1U);
}
