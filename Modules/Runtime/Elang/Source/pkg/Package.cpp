#include "Package.h"
#include "Base/Json.h"
#include "Base/IO.h"
#include "Base/Memory.h"

namespace eokas
{
    namespace
    {
        bool fail(PackageManifest& out, const String& message)
        {
            out.error = message;
            return false;
        }

        bool readNonemptyString(const HomNode& node, String& dest)
        {
            if (!node.isString() || node.asString().isEmpty())
                return false;
            dest = node.asString();
            return true;
        }

        void readStringField(HomNode& obj, const char* key, String& dest)
        {
            HomNode node = obj.get(key);
            if (node.isString())
                dest = node.asString();
        }

        bool contains(const std::vector<String>& items, const String& value)
        {
            for (const String& item : items)
            {
                if (item == value)
                    return true;
            }
            return false;
        }

        bool requireArray(const HomNode& node, PackageManifest& out, const char* missing, const char* notArray)
        {
            if (node.isNull())
                return fail(out, missing);
            if (!node.isArray())
                return fail(out, notArray);
            return true;
        }

        bool optionalObject(const HomNode& node, PackageManifest& out, const char* notObject, bool& present)
        {
            present = !node.isNull();
            if (!present)
                return true;
            if (!node.isObject())
                return fail(out, notObject);
            return true;
        }

        template<typename Fn>
        bool eachItem(const HomNode& node, Fn fn)
        {
            bool ok = true;
            node.foreach([&](const HomNode& item) {
                if (!ok)
                    return;
                if (!fn(item))
                    ok = false;
            });
            return ok;
        }

        template<typename Fn>
        bool eachKv(const HomNode& node, Fn fn)
        {
            bool ok = true;
            node.foreach([&](const String& key, const HomNode& val) {
                if (!ok)
                    return;
                if (!fn(key, val))
                    ok = false;
            });
            return ok;
        }

        String normalizeSlashes(const String& path)
        {
            return path.replace("\\", "/");
        }

        bool isSourceRelative(const String& path)
        {
            return normalizeSlashes(path).startsWith("Source/");
        }

        bool parseModules(const HomNode& node, PackageManifest& out)
        {
            if (!requireArray(
                    node,
                    out,
                    "eokas.pkg is missing required field 'modules'.",
                    "eokas.pkg field 'modules' must be an array of strings."))
                return false;

            return eachItem(node, [&](const HomNode& item) {
                if (!item.isString())
                    return fail(out, "eokas.pkg field 'modules' must be an array of strings.");
                String path = item.asString();
                if (path.isEmpty())
                    return fail(out, "eokas.pkg field 'modules' must not contain empty paths.");
                if (contains(out.modules, path))
                    return fail(out, String::format("eokas.pkg registers module '%s' more than once.", path.cstr()));
                out.modules.push_back(path);
                return true;
            });
        }

        bool parseCModules(const HomNode& node, PackageManifest& out)
        {
            bool present = false;
            if (!optionalObject(node, out, "eokas.pkg field 'cModules' must be an object.", present))
                return false;
            if (!present)
                return true;

            return eachKv(node, [&](const String& key, const HomNode& val) {
                if (key.isEmpty())
                    return fail(out, "eokas.pkg field 'cModules' must not contain empty module paths.");
                String header;
                if (!readNonemptyString(val, header))
                {
                    return fail(out, String::format(
                        "eokas.pkg cModules['%s'] must be a non-empty header path.",
                        key.cstr()));
                }
                if (!isSourceRelative(header))
                {
                    return fail(out, String::format(
                        "eokas.pkg cModules['%s'] must be a path under Source/.",
                        key.cstr()));
                }
                if (out.cModules.find(key) != out.cModules.end())
                    return fail(out, String::format("eokas.pkg registers cModules['%s'] more than once.", key.cstr()));
                out.cModules[key] = header;
                return true;
            });
        }

        bool parseDependencies(const HomNode& node, PackageManifest& out)
        {
            bool present = false;
            if (!optionalObject(node, out, "eokas.pkg field 'dependencies' must be an object.", present))
                return false;
            if (!present)
                return true;

            return eachKv(node, [&](const String& key, const HomNode& val) {
                if (key.isEmpty())
                    return fail(out, "eokas.pkg field 'dependencies' must not contain empty package names.");
                if (val.isString())
                {
                    return fail(out, String::format(
                        "dependency '%s' is a version constraint; this toolchain currently supports only path dependencies.",
                        key.cstr()));
                }
                if (!val.isObject())
                    return fail(out, String::format("dependency '%s' must be an object with field 'path'.", key.cstr()));

                HomNode depNode = val;
                HomNode pathNode = depNode.get("path");
                String path;
                if (!readNonemptyString(pathNode, path))
                    return fail(out, String::format("dependency '%s' is missing required field 'path'.", key.cstr()));

                PackageDep dep;
                dep.name = key;
                dep.path = path;
                out.dependencies.push_back(dep);
                return true;
            });
        }

        bool parseTarget(const HomNode& node, PackageManifest& out)
        {
            if (node.isNull())
                return fail(out, "eokas.pkg is missing required field 'target'.");
            if (!node.isObject())
                return fail(out, "eokas.pkg field 'target' must be an object.");

            HomNode obj = node;
            HomNode nameNode = obj.get("name");
            if (!nameNode.isNull() && !readNonemptyString(nameNode, out.target.name))
                return fail(out, "eokas.pkg field 'target.name' must be a non-empty string.");

            String kind;
            if (!readNonemptyString(obj.get("kind"), kind))
                return fail(out, "eokas.pkg is missing required field 'target.kind'.");
            if (kind == "static")
                out.target.kind = PackageTargetKind::Static;
            else if (kind == "dynamic")
                out.target.kind = PackageTargetKind::Dynamic;
            else if (kind == "executable")
                out.target.kind = PackageTargetKind::Executable;
            else
            {
                return fail(out, "eokas.pkg field 'target.kind' must be 'static', 'dynamic', or 'executable'.");
            }
            return true;
        }

        bool isAllowedCxxLang(const String& lang)
        {
            return lang == "C++@11" || lang == "C++@14" || lang == "C++@17" ||
                lang == "C++@20" || lang == "C++@23";
        }

        bool validateLang(PackageManifest& out, bool cModulesPresent)
        {
            if (out.lang.isEmpty())
                return fail(out, "eokas.pkg is missing required field 'package.lang'.");
            if (out.lang != "Eokas@01" && !isAllowedCxxLang(out.lang))
            {
                return fail(out,
                    "eokas.pkg field 'package.lang' must be 'Eokas@01' or 'C++@11'/'C++@14'/'C++@17'/'C++@20'/'C++@23'.");
            }

            if (out.isEokas())
            {
                if (cModulesPresent)
                    return fail(out, "Eokas@01 packages must not contain 'cModules'.");
                return true;
            }

            if (!cModulesPresent)
            {
                return fail(out, String::format(
                    "%s packages must contain 'cModules'.",
                    out.lang.cstr()));
            }
            if (out.cModules.size() != out.modules.size())
            {
                return fail(out, String::format(
                    "%s package 'modules' and 'cModules' keys must be the same set.",
                    out.lang.cstr()));
            }
            for (const String& path : out.modules)
            {
                if (out.cModules.find(path) == out.cModules.end())
                {
                    return fail(out, String::format(
                        "%s package module '%s' is missing from 'cModules'.",
                        out.lang.cstr(),
                        path.cstr()));
                }
            }
            return true;
        }
    }

    bool PackageManifest::loadFile(const String& path, PackageManifest& out)
    {
        out = PackageManifest();
        FileStream in(path, "rb");
        if (!in.open())
            return fail(out, String::format("failed to read '%s'.", path.cstr()));
        size_t size = in.size();
        if (size == 0)
            return fail(out, String::format("'%s' is empty.", path.cstr()));
        MemoryBuffer buffer(size);
        in.read(buffer.data(), buffer.size());
        in.close();
        String text((const char*)buffer.data(), buffer.size());
        if (text.startsWith("\xEF\xBB\xBF"))
            text = text.substr(3);
        return loadJson(text, out);
    }

    bool PackageManifest::loadJson(const String& source, PackageManifest& out)
    {
        out = PackageManifest();
        HomNode root = JSON::parse(source);
        if (!root.isObject())
            return fail(out, "eokas.pkg is not valid JSON.");

        HomNode packageNode = root.get("package");
        if (packageNode.isObject())
        {
            readStringField(packageNode, "name", out.name);
            readStringField(packageNode, "version", out.version);
            readStringField(packageNode, "lang", out.lang);
        }

        if (!parseModules(root.get("modules"), out))
            return false;

        HomNode cModulesNode = root.get("cModules");
        bool cModulesPresent = !cModulesNode.isNull();
        if (!parseCModules(cModulesNode, out))
            return false;
        if (!validateLang(out, cModulesPresent))
            return false;

        if (!parseDependencies(root.get("dependencies"), out))
            return false;
        return parseTarget(root.get("target"), out);
    }

    bool PackageManifest::isCxx() const
    {
        return lang == "C++@11" || lang == "C++@14" || lang == "C++@17" ||
            lang == "C++@20" || lang == "C++@23";
    }

    String PackageManifest::cxxYear() const
    {
        return isCxx() ? lang.substr(4) : "";
    }

    bool PackageManifest::hasModule(const String& modulePath) const
    {
        return contains(modules, modulePath);
    }

    String PackageManifest::artifactName() const
    {
        return target.name.isEmpty() ? name : target.name;
    }
}
