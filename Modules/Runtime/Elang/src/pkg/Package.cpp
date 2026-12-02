#include "Package.h"
#include "Base/Json.h"
#include "Base/IO.h"
#include "Base/Memory.h"

namespace eokas
{
    namespace
    {
        String normalize_slashes(const String& path)
        {
            return path.replace("\\", "/");
        }

        bool is_source_relative(const String& path)
        {
            String n = normalize_slashes(path);
            return n.startsWith("Source/");
        }

        bool parse_modules(const HomNode& node, package_manifest_t& out)
        {
            if (node.isNull())
            {
                out.error = "eokas.pkg is missing required field 'modules'.";
                return false;
            }
            if (!node.isArray())
            {
                out.error = "eokas.pkg field 'modules' must be an array of strings.";
                return false;
            }

            bool ok = true;
            node.foreach([&](const HomNode& item) {
                if (!ok)
                    return;
                if (!item.isString())
                {
                    out.error = "eokas.pkg field 'modules' must be an array of strings.";
                    ok = false;
                    return;
                }
                String path = item.asString();
                if (path.isEmpty())
                {
                    out.error = "eokas.pkg field 'modules' must not contain empty paths.";
                    ok = false;
                    return;
                }
                for (const String& existing : out.modules)
                {
                    if (existing == path)
                    {
                        out.error = String::format("eokas.pkg registers module '%s' more than once.", path.cstr());
                        ok = false;
                        return;
                    }
                }
                out.modules.push_back(path);
            });
            return ok;
        }

        bool parse_c_modules(const HomNode& node, package_manifest_t& out)
        {
            if (node.isNull())
                return true;
            if (!node.isObject())
            {
                out.error = "eokas.pkg field 'cModules' must be an object.";
                return false;
            }

            bool ok = true;
            node.foreach([&](const String& key, const HomNode& val) {
                if (!ok)
                    return;
                if (key.isEmpty())
                {
                    out.error = "eokas.pkg field 'cModules' must not contain empty module paths.";
                    ok = false;
                    return;
                }
                if (!val.isString() || val.asString().isEmpty())
                {
                    out.error = String::format(
                        "eokas.pkg cModules['%s'] must be a non-empty header path.",
                        key.cstr());
                    ok = false;
                    return;
                }
                String header = val.asString();
                if (!is_source_relative(header))
                {
                    out.error = String::format(
                        "eokas.pkg cModules['%s'] must be a path under Source/.",
                        key.cstr());
                    ok = false;
                    return;
                }
                if (out.cModules.find(key) != out.cModules.end())
                {
                    out.error = String::format("eokas.pkg registers cModules['%s'] more than once.", key.cstr());
                    ok = false;
                    return;
                }
                out.cModules[key] = header;
            });
            return ok;
        }

        bool parse_dependencies(const HomNode& node, package_manifest_t& out)
        {
            if (node.isNull())
                return true;
            if (!node.isObject())
            {
                out.error = "eokas.pkg field 'dependencies' must be an object.";
                return false;
            }

            bool ok = true;
            node.foreach([&](const String& key, const HomNode& val) {
                if (!ok)
                    return;
                if (key.isEmpty())
                {
                    out.error = "eokas.pkg field 'dependencies' must not contain empty package names.";
                    ok = false;
                    return;
                }
                if (val.isString())
                {
                    out.error = String::format(
                        "dependency '%s' is a version constraint; this toolchain currently supports only path dependencies.",
                        key.cstr());
                    ok = false;
                    return;
                }
                if (!val.isObject())
                {
                    out.error = String::format("dependency '%s' must be an object with field 'path'.", key.cstr());
                    ok = false;
                    return;
                }
                HomNode depNode = val;
                HomNode pathNode = depNode.get("path");
                if (!pathNode.isString() || pathNode.asString().isEmpty())
                {
                    out.error = String::format("dependency '%s' is missing required field 'path'.", key.cstr());
                    ok = false;
                    return;
                }

                package_dep_t dep;
                dep.name = key;
                dep.path = pathNode.asString();
                out.dependencies.push_back(dep);
            });
            return ok;
        }

        bool parse_bins(const HomNode& node, package_manifest_t& out)
        {
            if (node.isNull())
                return true;
            if (!node.isArray())
            {
                out.error = "eokas.pkg field 'bins' must be an array.";
                return false;
            }

            bool ok = true;
            node.foreach([&](const HomNode& rawItem) {
                if (!ok)
                    return;
                HomNode item = rawItem;
                if (!item.isObject())
                {
                    out.error = "eokas.pkg bins items must be objects.";
                    ok = false;
                    return;
                }

                HomNode nameNode = item.get("name");
                HomNode moduleNode = item.get("module");
                if (!nameNode.isString() || nameNode.asString().isEmpty())
                {
                    out.error = "eokas.pkg bins item is missing required field 'name'.";
                    ok = false;
                    return;
                }
                if (!moduleNode.isString() || moduleNode.asString().isEmpty())
                {
                    out.error = String::format(
                        "eokas.pkg bins item '%s' is missing required field 'module'.",
                        nameNode.asString().cstr());
                    ok = false;
                    return;
                }

                package_bin_t bin;
                bin.name = nameNode.asString();
                bin.module = moduleNode.asString();

                HomNode pathNode = item.get("path");
                if (pathNode.isNull())
                    bin.path = "Source/main.eokas";
                else if (pathNode.isString() && !pathNode.asString().isEmpty())
                    bin.path = pathNode.asString();
                else
                {
                    out.error = String::format(
                        "eokas.pkg bins item '%s' has invalid field 'path'.",
                        bin.name.cstr());
                    ok = false;
                    return;
                }

                if (!out.has_module(bin.module))
                {
                    out.error = String::format(
                        "eokas.pkg bins item '%s' names module '%s' which is not in 'modules'.",
                        bin.name.cstr(), bin.module.cstr());
                    ok = false;
                    return;
                }

                for (const package_bin_t& existing : out.bins)
                {
                    if (existing.name == bin.name)
                    {
                        out.error = String::format("eokas.pkg registers bin '%s' more than once.", bin.name.cstr());
                        ok = false;
                        return;
                    }
                }

                out.bins.push_back(bin);
            });
            return ok;
        }

        bool validate_lang(package_manifest_t& out, bool cModulesPresent)
        {
            if (out.lang.isEmpty())
            {
                out.error = "eokas.pkg is missing required field 'package.lang'.";
                return false;
            }
            if (out.lang != "Eokas@01" && out.lang != "C@11")
            {
                out.error = "eokas.pkg field 'package.lang' must be 'Eokas@01' or 'C@11'.";
                return false;
            }

            if (out.is_eokas())
            {
                if (cModulesPresent)
                {
                    out.error = "Eokas@01 packages must not contain 'cModules'.";
                    return false;
                }
                return true;
            }

            if (!cModulesPresent)
            {
                out.error = "C@11 packages must contain 'cModules'.";
                return false;
            }
            if (out.cModules.size() != out.modules.size())
            {
                out.error = "C@11 package 'modules' and 'cModules' keys must be the same set.";
                return false;
            }
            for (const String& path : out.modules)
            {
                if (out.cModules.find(path) == out.cModules.end())
                {
                    out.error = String::format(
                        "C@11 package module '%s' is missing from 'cModules'.",
                        path.cstr());
                    return false;
                }
            }
            return true;
        }
    }

    bool package_manifest_t::load_file(const String& path, package_manifest_t& out)
    {
        out = package_manifest_t();
        FileStream in(path, "rb");
        if (!in.open())
        {
            out.error = String::format("failed to read '%s'.", path.cstr());
            return false;
        }
        size_t size = in.size();
        if (size == 0)
        {
            out.error = String::format("'%s' is empty.", path.cstr());
            return false;
        }
        MemoryBuffer buffer(size);
        in.read(buffer.data(), buffer.size());
        in.close();
        String text((const char*)buffer.data(), buffer.size());
        if (text.startsWith("\xEF\xBB\xBF"))
            text = text.substr(3);
        return load_json(text, out);
    }

    bool package_manifest_t::load_json(const String& source, package_manifest_t& out)
    {
        out = package_manifest_t();
        HomNode root = JSON::parse(source);
        if (!root.isObject())
        {
            out.error = "eokas.pkg is not valid JSON.";
            return false;
        }

        HomNode packageNode = root.get("package");
        if (packageNode.isObject())
        {
            HomNode nameNode = packageNode.get("name");
            if (nameNode.isString())
                out.name = nameNode.asString();
            HomNode versionNode = packageNode.get("version");
            if (versionNode.isString())
                out.version = versionNode.asString();
            HomNode langNode = packageNode.get("lang");
            if (langNode.isString())
                out.lang = langNode.asString();
        }

        if (!parse_modules(root.get("modules"), out))
            return false;

        HomNode cModulesNode = root.get("cModules");
        bool cModulesPresent = !cModulesNode.isNull();
        if (!parse_c_modules(cModulesNode, out))
            return false;
        if (!validate_lang(out, cModulesPresent))
            return false;

        if (!parse_dependencies(root.get("dependencies"), out))
            return false;
        if (!parse_bins(root.get("bins"), out))
            return false;
        return true;
    }

    bool package_manifest_t::has_module(const String& modulePath) const
    {
        for (const String& item : modules)
        {
            if (item == modulePath)
                return true;
        }
        return false;
    }

    const package_bin_t* package_manifest_t::select_bin(const String& name, String& error) const
    {
        if (bins.empty())
        {
            error = "package is not executable: eokas.pkg has no bins.";
            return nullptr;
        }
        if (!name.isEmpty())
        {
            for (const package_bin_t& bin : bins)
            {
                if (bin.name == name)
                    return &bin;
            }
            error = String::format("bin '%s' is not defined.", name.cstr());
            return nullptr;
        }
        if (bins.size() != 1)
        {
            error = "multiple bins: specify --bin <name>.";
            return nullptr;
        }
        return &bins[0];
    }
}
