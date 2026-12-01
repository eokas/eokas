#include "Unit.h"

using namespace eokas;

EOKAS_TEST_CASE(cli) {
    int ran = 0;
    String name;
    cli::Command program("tool", "demo");
    program.subCommand("run", "run a container")
        .option("--name,-n", "container name", "")
        .action([&](const cli::Command& cmd) {
            ran += 1;
            name = cmd.fetchValue("-n").string();
        });

    const char* argv[] = {"tool", "run", "-n", "eokas"};
    program.exec(4, argv);
    EOKAS_EXPECT(ran == 1);
    EOKAS_EXPECT(name == "eokas");
    EOKAS_EXPECT(program.fetchCommand("run").has_value());
    EOKAS_EXPECT(!program.fetchCommand("missing").has_value());
    EOKAS_EXPECT(program.toString().contains("tool"));
    return 0;
}

EOKAS_TEST_CASE(cli_remaining_args) {
    std::vector<String> extras;
    cli::Command program("tool", "demo");
    program.subCommand("run", "run")
        .option("--bin", "bin name", "")
        .action([&](const cli::Command& cmd) {
            extras = cmd.remaining();
        });

    const char* noOpts[] = {"tool", "run"};
    program.exec(2, noOpts);
    EOKAS_EXPECT(extras.empty());

    extras.clear();
    const char* passthrough[] = {"tool", "run", "--", "a", "b"};
    program.exec(5, passthrough);
    EOKAS_EXPECT(extras.size() == 2);
    EOKAS_EXPECT(extras[0] == "a");
    EOKAS_EXPECT(extras[1] == "b");

    extras.clear();
    const char* mixed[] = {"tool", "run", "--bin", "app", "x", "y"};
    program.exec(6, mixed);
    EOKAS_EXPECT(program.fetchCommand("run").has_value());
    EOKAS_EXPECT(extras.size() == 2);
    EOKAS_EXPECT(extras[0] == "x");
    EOKAS_EXPECT(extras[1] == "y");
    return 0;
}
