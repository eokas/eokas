#include "HostToolchain.h"

#include "Base/IO.h"
#include "Base/Process.h"

#include <cstdio>
#include <cstdlib>

namespace eokas
{
    namespace
    {
        String commandArg(const String& value)
        {
            if (value.contains(" ") || value.contains("\t"))
                return shellQuote(value);
            return value;
        }

        bool toolExists(const char* name)
        {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
            String probe = String::format("where %s >nul 2>nul", name);
#else
            String probe = String::format("command -v %s >/dev/null 2>&1", name);
#endif
            return Process::run(probe) == 0;
        }

        String joinQuoted(const std::vector<String>& items)
        {
            String extra;
            for (const String& item : items)
            {
                extra += " ";
                extra += shellQuote(item);
            }
            return extra;
        }

        String stdFlag(const String& year, bool msvc)
        {
            String y = year.isEmpty() ? String("17") : year;
            if (msvc)
            {
                if (y == "11" || y == "14")
                    return "/std:c++14";
                if (y == "17")
                    return "/std:c++17";
                if (y == "20")
                    return "/std:c++20";
                if (y == "23")
                    return "/std:c++23";
                return "/std:c++latest";
            }
            return String::format("-std=c++%s", y.cstr());
        }

        String includeFlags(const std::vector<String>& dirs, bool msvc)
        {
            String flags;
            for (const String& dir : dirs)
            {
                if (!File::isFolder(dir))
                    continue;
                flags += msvc ? " /I" : " -I";
                flags += shellQuote(dir);
            }
            return flags;
        }

        String compilerPdb(const String& outDir)
        {
            return File::combinePath(outDir, "vc140.pdb");
        }

        String linkerPdb(const String& outPath)
        {
            return File::combinePath(File::basePath(outPath), File::fileNameWithoutExtension(outPath) + ".pdb");
        }

        String importLib(const String& sharedPath)
        {
            if (sharedPath.endsWith(".dll"))
                return sharedPath.substr(0, sharedPath.length() - 4) + ".lib";
            return sharedPath + ".lib";
        }

        String findArchiver(const HostCxx& cxx)
        {
            if (cxx.msvc)
                return toolExists("lib") ? String("lib") : String("");
            if (toolExists("ar"))
                return "ar";
            if (toolExists("llvm-ar"))
                return "llvm-ar";
            return "";
        }

        bool runTool(const String& cmd, const char* what, String& error)
        {
            int status = Process::run(cmd);
            if (status != 0)
            {
                error = String::format("%s exited with status %d.", what, status);
                return false;
            }
            return true;
        }
    }

    String shellQuote(const String& value)
    {
        String escaped = "\"";
        const char* p = value.cstr();
        for (size_t i = 0; p != nullptr && p[i] != '\0'; i++)
        {
            if (p[i] == '"')
                escaped += "\\\"";
            else
                escaped += String::format("%c", p[i]);
        }
        escaped += "\"";
        return escaped;
    }

    bool HostToolchain::find(HostCxx& out, String& error)
    {
        out = HostCxx();
        const char* env = std::getenv("EOKAS_CXX");
        if (env != nullptr && env[0] != '\0')
            out.command = env;
        else
        {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
            const char* names[] = { "cl", "g++", "clang++" };
#else
            const char* names[] = { "g++", "clang++" };
#endif
            for (const char* name : names)
            {
                if (!toolExists(name))
                    continue;
                out.command = name;
                break;
            }
        }
        if (out.command.isEmpty())
        {
            error = "no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).";
            return false;
        }
        out.msvc = File::fileNameWithoutExtension(out.command) == "cl";
        return true;
    }

    String HostToolchain::objectExtension()
    {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return ".obj";
#else
        return ".o";
#endif
    }

    String HostToolchain::artifactFileName(const String& name, PackageTargetKind kind)
    {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        if (kind == PackageTargetKind::Executable)
            return name + ".exe";
        if (kind == PackageTargetKind::Static)
            return name + ".lib";
        return name + ".dll";
#elif _EOKAS_OS == _EOKAS_OS_MACOS
        if (kind == PackageTargetKind::Executable)
            return name;
        if (kind == PackageTargetKind::Static)
            return String("lib") + name + ".a";
        return String("lib") + name + ".dylib";
#else
        if (kind == PackageTargetKind::Executable)
            return name;
        if (kind == PackageTargetKind::Static)
            return String("lib") + name + ".a";
        return String("lib") + name + ".so";
#endif
    }

    bool HostToolchain::compile(
        const HostCxx& cxx,
        const HostCompileOptions& options,
        const std::vector<HostCompileUnit>& units,
        String& error)
    {
        if (units.empty())
            return true;

        String standard = stdFlag(options.standard, cxx.msvc);
        String includes = includeFlags(options.includeDirs, cxx.msvc);
        const char* dynDef = "";
        if (options.dynamicLibrary)
            dynDef = cxx.msvc ? " /DEOKAS_DYNAMIC" : " -DEOKAS_DYNAMIC";

        for (const HostCompileUnit& unit : units)
        {
            String cmd;
            if (cxx.msvc)
            {
                const char* asCpp = unit.source.endsWith(".c") ? " /TP" : "";
                cmd = String::format("%s /nologo %s /EHsc /c%s%s%s /Fo%s /Fd%s %s",
                    commandArg(cxx.command).cstr(),
                    standard.cstr(),
                    asCpp,
                    dynDef,
                    includes.cstr(),
                    shellQuote(unit.object).cstr(),
                    shellQuote(compilerPdb(File::basePath(unit.object))).cstr(),
                    shellQuote(unit.source).cstr());
            }
            else
            {
                cmd = String::format("%s %s -c -fPIC%s%s -o %s %s",
                    commandArg(cxx.command).cstr(),
                    standard.cstr(),
                    dynDef,
                    includes.cstr(),
                    shellQuote(unit.object).cstr(),
                    shellQuote(unit.source).cstr());
            }
            if (options.label.isEmpty())
                printf("=> Host compile object: %s\n", cmd.cstr());
            else
                printf("=> Host %s compile: %s\n", options.label.cstr(), cmd.cstr());
            if (!runTool(cmd, "host C++ compiler", error))
                return false;
        }
        return true;
    }

    bool HostToolchain::link(
        const HostCxx& cxx,
        PackageTargetKind kind,
        const std::vector<String>& objects,
        const std::vector<String>& extra,
        const String& output,
        String& error)
    {
        if (objects.empty())
        {
            if (kind == PackageTargetKind::Executable)
                error = "cannot create an executable with no object files.";
            else if (kind == PackageTargetKind::Dynamic)
                error = "cannot create a dynamic library with no object files.";
            else
                error = "cannot create a static library with no object files.";
            return false;
        }

        String objectsArg = joinQuoted(objects);
        String extraArg = joinQuoted(extra);
        String cmd;
        const char* what = "host C++ compiler";

        if (kind == PackageTargetKind::Static)
        {
            String archiver = findArchiver(cxx);
            if (archiver.isEmpty())
            {
                error = "no host archiver found (lib.exe or ar).";
                return false;
            }
            if (archiver == "lib")
            {
                cmd = String::format("%s /nologo /OUT:%s%s",
                    commandArg(archiver).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr());
            }
            else
            {
                cmd = String::format("%s rcs %s%s",
                    commandArg(archiver).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr());
            }
            printf("=> Host archive: %s\n", cmd.cstr());
            what = "host archiver";
        }
        else if (kind == PackageTargetKind::Dynamic)
        {
            if (cxx.msvc)
            {
                cmd = String::format("%s /nologo /LD /Fe%s%s%s /link /IMPLIB:%s /PDB:%s",
                    commandArg(cxx.command).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr(),
                    extraArg.cstr(),
                    shellQuote(importLib(output)).cstr(),
                    shellQuote(linkerPdb(output)).cstr());
            }
            else
            {
                cmd = String::format("%s -shared -fPIC -o %s%s%s",
                    commandArg(cxx.command).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr(),
                    extraArg.cstr());
            }
            printf("=> Host link shared: %s\n", cmd.cstr());
        }
        else
        {
            if (cxx.msvc)
            {
                cmd = String::format("%s /nologo /EHsc /Fe%s%s%s /link /PDB:%s",
                    commandArg(cxx.command).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr(),
                    extraArg.cstr(),
                    shellQuote(linkerPdb(output)).cstr());
            }
            else
            {
                cmd = String::format("%s -o %s%s%s",
                    commandArg(cxx.command).cstr(),
                    shellQuote(output).cstr(),
                    objectsArg.cstr(),
                    extraArg.cstr());
            }
            printf("=> Host link executable: %s\n", cmd.cstr());
        }
        return runTool(cmd, what, error);
    }
}
