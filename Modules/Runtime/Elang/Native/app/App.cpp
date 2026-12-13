#include "App.h"
#include "PackageBuild.h"

#include "Base/IO.h"

#include <exception>
#include <stdio.h>
#include <vector>

using namespace eokas;

static void about(void)
{
    printf("eokas %s\n", _ELANG_VERSION);
}

static void help(void)
{
    printf(
        "\nhelp\n"
        "\tPrint command line help message.\n"
        "\ncompile --file <path>\n"
        "\tCompile a single .eokas file to C++.\n"
        "\nbuild [--release]\n"
        "\tBuild the current package according to target.kind.\n"
        "\nrun [--release] [--] [<arg>...]\n"
        "\tBuild and run the current package's entry function.\n"
        "\nrun --file <path> [--] [<arg>...]\n"
        "\tCompile, build, and run a single .eokas file.\n"
    );
}

static int fail(const String& message)
{
    printf("\033[31mERROR: %s\033[0m\n", message.cstr());
    return 1;
}

int main(int argc, char** argv)
{
    cli::Command program(argv[0]);
    int exitCode = 0;
    String error;
    bool failed = false;

    program.action([&](const cli::Command&) -> void {
        about();
    });

    program.subCommand("help", "")
        .action([&](const cli::Command&) -> void {
            help();
        });

    program.subCommand("compile", "")
        .option("--file,-f", "", "")
        .action([&](const cli::Command& cmd) -> void {
            String file = cmd.fetchValue("--file").string();
            if (file.isEmpty())
            {
                error = "The argument 'file' is empty.";
                failed = true;
                return;
            }
            if (!compileSourceFile(file, false, {}, exitCode, error))
                failed = true;
        });

    program.subCommand("run", "")
        .option("--file,-f", "", "")
        .option("--release", "", "")
        .action([&](const cli::Command& cmd) -> void {
            String file = cmd.fetchValue("--file").string();
            bool release = cmd.fetchValue("--release").string() == "true";
            const std::vector<String>& args = cmd.remaining();

            if (!file.isEmpty())
            {
                if (!File::exists(file))
                {
                    error = String::format("The source file '%s' is not found.", file.cstr());
                    failed = true;
                    return;
                }
                if (!compileSourceFile(file, true, args, exitCode, error))
                    failed = true;
                return;
            }

            BuildRequest request;
            request.release = release;
            request.run = true;
            request.args = args;
            if (!buildCurrentPackage(request, exitCode, error))
                failed = true;
        });

    program.subCommand("build", "")
        .option("--release", "", "")
        .action([&](const cli::Command& cmd) -> void {
            BuildRequest request;
            request.release = cmd.fetchValue("--release").string() == "true";
            if (!buildCurrentPackage(request, exitCode, error))
                failed = true;
        });

    try
    {
        program.exec(argc, argv);
    }
    catch (const std::exception& e)
    {
        return fail(e.what());
    }
    if (failed)
        return fail(error);
    return exitCode;
}
