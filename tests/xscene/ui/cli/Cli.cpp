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

#include "fakes/ManagerBench.hpp"
#include "xscene/ui/cli/Cli.hpp"
#include <gtest/gtest.h>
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
