#include "Package.h"
#include "Base/Json.h"
#include "Base/IO.h"
#include "Base/Memory.h"
#include "../compiler/Parser.h"

namespace eokas
{
    namespace
    {
        bool fail(PackageManifest& out, const String& message)
        {
            out.error = message;
            return false;
        }

        bool failLock(PackageLock& out, const String& message)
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

        bool isAllowedEokasEngine(const String& engine)
        {
            return engine == "eokas@01" || engine == "eokas@02" || engine == "eokas@03";
        }

        bool isImplementedEokasEngine(const String& engine)
        {
            return engine == "eokas@01";
        }

        bool isAllowedCxxEngine(const String& engine)
        {
            return engine == "cxx@11" || engine == "cxx@14" || engine == "cxx@17" ||
                engine == "cxx@20" || engine == "cxx@23";
        }

        bool isValidPackageName(const String& name)
        {
            const char* p = name.cstr();
            if (p == nullptr || p[0] < 'a' || p[0] > 'z')
                return false;
            for (size_t i = 1; p[i] != '\0'; i++)
            {
                char c = p[i];
                bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                    c == '.' || c == '_' || c == '-';
                if (!ok)
                    return false;
            }
            return true;
        }

        bool isPackageRelativeDir(const String& path)
        {
            String n = normalizeSlashes(path);
            if (n.isEmpty())
                return false;
            if (n.startsWith("/") || n.startsWith("\\"))
                return false;
            if (n.contains(".."))
                return false;
            if (n.length() >= 2 && n.at(1) == ':')
                return false;
            return true;
        }

        String packageRelativeToFsPath(const String& rel)
        {
            String n = normalizeSlashes(rel);
            while (n.startsWith("./"))
                n = n.substr(2);
            while (n.endsWith("/") && n.length() > 1)
                n = n.substr(0, n.length() - 1);
            return n;
        }

        bool parseOptionalSourceDir(
            const HomNode& obj,
            const char* field,
            String& dest,
            PackageManifest& out)
        {
            HomNode node = obj.get("source");
            if (node.isNull())
                return true;
            if (!readNonemptyString(node, dest))
            {
                return fail(out, String::format(
                    "eokas.pkg field '%s' must be a non-empty string.",
                    field).cstr());
            }
            dest = normalizeSlashes(dest);
            if (!isPackageRelativeDir(dest))
            {
                return fail(out, String::format(
                    "eokas.pkg field '%s' must be a path relative to the package root.",
                    field).cstr());
            }
            return true;
        }

        bool isNativeHeaderRelative(const String& path)
        {
            String n = normalizeSlashes(path);
            if (n.isEmpty())
                return false;
            if (n.startsWith("/") || n.startsWith("\\"))
                return false;
            if (n.contains(".."))
                return false;
            if (n.startsWith("Source/") || n.startsWith("Native/"))
                return false;
            if (n.length() >= 2 && n.at(1) == ':')
                return false;
            return true;
        }

        bool isAllowedNativeHeaderExt(const String& ext)
        {
            return ext == ".h" || ext == ".hpp" || ext == ".hh" || ext == ".hxx";
        }

        bool isCanonicalNativeHeaderPath(const String& modulePath, const String& header)
        {
            String n = normalizeSlashes(header);
            if (n.contains("/"))
                return false;
            size_t dot = n.rfind('.');
            if (dot == String::npos || dot == 0)
                return false;
            String base = n.substr(0, dot);
            String ext = n.substr(dot);
            if (!isAllowedNativeHeaderExt(ext))
                return false;
            return base == modulePath;
        }

        bool parseEokasModules(const HomNode& node, PackageManifest& out)
        {
            if (node.isNull())
                return fail(out, "eokas.pkg field 'eokas.modules' is required.");
            if (!node.isArray())
                return fail(out, "eokas.pkg field 'eokas.modules' must be an array of strings.");

            return eachItem(node, [&](const HomNode& item) {
                if (!item.isString())
                    return fail(out, "eokas.pkg field 'eokas.modules' must be an array of strings.");
                String path = item.asString();
                if (path.isEmpty())
                    return fail(out, "eokas.pkg field 'eokas.modules' must not contain empty paths.");
                if (!Parser::isValidModulePath(path))
                {
                    return fail(out, String::format(
                        "eokas.pkg field 'eokas.modules' entry '%s' is not a valid ModulePath.",
                        path.cstr()));
                }
                if (contains(out.eokas.modules, path))
                {
                    return fail(out, String::format(
                        "eokas.pkg registers eokas module '%s' more than once.",
                        path.cstr()));
                }
                out.eokas.modules.push_back(path);
                return true;
            });
        }

        bool parseEokasSection(const HomNode& node, PackageManifest& out)
        {
            bool present = false;
            if (!optionalObject(node, out, "eokas.pkg field 'eokas' must be an object.", present))
                return false;
            if (!present)
                return true;

            out.eokas.present = true;
            out.eokas.source = "./Source/";
            HomNode obj = node;
            if (!parseOptionalSourceDir(obj, "eokas.source", out.eokas.source, out))
                return false;
            if (!readNonemptyString(obj.get("engine"), out.eokas.engine))
                return fail(out, "eokas.pkg field 'eokas.engine' must be a non-empty string.");
            if (!isAllowedEokasEngine(out.eokas.engine))
            {
                return fail(out,
                    "eokas.pkg field 'eokas.engine' must be 'eokas@01', 'eokas@02', or 'eokas@03'.");
            }
            if (!isImplementedEokasEngine(out.eokas.engine))
            {
                return fail(out, String::format(
                    "this toolchain does not support Eokas engine '%s'.",
                    out.eokas.engine.cstr()));
            }
            return parseEokasModules(obj.get("modules"), out);
        }

        bool parseNativeModules(const HomNode& node, PackageManifest& out)
        {
            if (node.isNull())
                return fail(out, "eokas.pkg field 'native.modules' is required.");
            if (!node.isObject())
                return fail(out, "eokas.pkg field 'native.modules' must be an object.");

            return eachKv(node, [&](const String& key, const HomNode& val) {
                if (key.isEmpty())
                    return fail(out, "eokas.pkg field 'native.modules' must not contain empty module paths.");
                if (!Parser::isValidModulePath(key))
                {
                    return fail(out, String::format(
                        "eokas.pkg native.modules key '%s' is not a valid ModulePath.",
                        key.cstr()));
                }
                String header;
                if (!readNonemptyString(val, header))
                {
                    return fail(out, String::format(
                        "eokas.pkg native.modules['%s'] must be a non-empty header path.",
                        key.cstr()));
                }
                if (!isNativeHeaderRelative(header))
                {
                    return fail(out, String::format(
                        "eokas.pkg native.modules['%s'] must be a path relative to the native source directory.",
                        key.cstr()));
                }
                if (!isCanonicalNativeHeaderPath(key, header))
                {
                    return fail(out, String::format(
                        "eokas.pkg native.modules['%s'] must map to %s.h or .hpp/.hh/.hxx in the native source directory.",
                        key.cstr(), key.cstr()));
                }
                if (out.native.modules.find(key) != out.native.modules.end())
                {
                    return fail(out, String::format(
                        "eokas.pkg registers native module '%s' more than once.",
                        key.cstr()));
                }
                out.native.modules[key] = normalizeSlashes(header);
                return true;
            });
        }

        bool parseNativeSection(const HomNode& node, PackageManifest& out)
        {
            bool present = false;
            if (!optionalObject(node, out, "eokas.pkg field 'native' must be an object.", present))
                return false;
            if (!present)
                return true;

            out.native.present = true;
            out.native.source = "./Native/";
            HomNode obj = node;
            if (!parseOptionalSourceDir(obj, "native.source", out.native.source, out))
                return false;
            if (!readNonemptyString(obj.get("engine"), out.native.engine))
                return fail(out, "eokas.pkg field 'native.engine' must be a non-empty string.");
            if (!isAllowedCxxEngine(out.native.engine))
            {
                return fail(out,
                    "eokas.pkg field 'native.engine' must be 'cxx@11', 'cxx@14', 'cxx@17', 'cxx@20', or 'cxx@23'.");
            }
            return parseNativeModules(obj.get("modules"), out);
        }

        bool parseDependencyField(
            const HomNode& node,
            PackageManifest& out,
            const char* field,
            std::vector<PackageDep>& dest)
        {
            bool present = false;
            String typeError = String::format("eokas.pkg field '%s' must be an object.", field);
            if (!optionalObject(node, out, typeError.cstr(), present))
                return false;
            if (!present)
                return true;

            String emptyError = String::format(
                "eokas.pkg field '%s' must not contain empty package names.", field);
            return eachKv(node, [&](const String& key, const HomNode& val) {
                if (key.isEmpty())
                    return fail(out, emptyError);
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
                dest.push_back(dep);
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

        String readFileText(const String& path, String& error)
        {
            FileStream in(path, "rb");
            if (!in.open())
            {
                error = String::format("failed to read '%s'.", path.cstr());
                return "";
            }
            size_t size = in.size();
            if (size == 0)
                return "";
            MemoryBuffer buffer(size);
            in.read(buffer.data(), buffer.size());
            in.close();
            String text((const char*)buffer.data(), buffer.size());
            if (text.startsWith("\xEF\xBB\xBF"))
                text = text.substr(3);
            return text;
        }
    }

    bool PackageManifest::loadFile(const String& path, PackageManifest& out)
    {
        out = PackageManifest();
        String error;
        String text = readFileText(path, error);
        if (!error.isEmpty())
            return fail(out, error);
        if (text.isEmpty())
            return fail(out, String::format("'%s' is empty.", path.cstr()));
        return loadJson(text, out);
    }

    bool PackageManifest::loadJson(const String& source, PackageManifest& out)
    {
        out = PackageManifest();
        HomNode root = JSON::parse(source);
        if (!root.isObject())
            return fail(out, "eokas.pkg is not valid JSON.");

        if (!readNonemptyString(root.get("name"), out.name))
            return fail(out, "eokas.pkg is missing required field 'name'.");
        if (!isValidPackageName(out.name))
            return fail(out, "eokas.pkg field 'name' must match '^[a-z][a-z0-9._-]*$'.");
        if (!readNonemptyString(root.get("version"), out.version))
            return fail(out, "eokas.pkg is missing required field 'version'.");
        readStringField(root, "description", out.description);

        if (!parseEokasSection(root.get("eokas"), out))
            return false;
        if (!parseNativeSection(root.get("native"), out))
            return false;
        if (!out.hasEokas() && !out.hasNative())
            return fail(out, "eokas.pkg must contain 'eokas' and/or 'native'.");

        if (!parseDependencyField(root.get("dependencies"), out, "dependencies", out.dependencies))
            return false;
        if (!parseDependencyField(root.get("devDependencies"), out, "devDependencies", out.devDependencies))
            return false;
        return parseTarget(root.get("target"), out);
    }

    String PackageManifest::cxxYear() const
    {
        if (!native.present || !native.engine.startsWith("cxx@"))
            return "";
        return native.engine.substr(4);
    }

    bool PackageManifest::hasModule(const String& modulePath) const
    {
        if (contains(eokas.modules, modulePath))
            return true;
        return native.modules.find(modulePath) != native.modules.end();
    }

    String PackageManifest::artifactName() const
    {
        return target.name.isEmpty() ? name : target.name;
    }

    String PackageManifest::eokasSourceRoot(const String& pkgRoot) const
    {
        String rel = hasEokas() ? eokas.source : String("./Source/");
        return File::combinePath(pkgRoot, packageRelativeToFsPath(rel));
    }

    String PackageManifest::nativeSourceRoot(const String& pkgRoot) const
    {
        String rel = hasNative() ? native.source : String("./Native/");
        return File::combinePath(pkgRoot, packageRelativeToFsPath(rel));
    }

    String PackageManifest::nativeHeaderPath(const String& pkgRoot, const String& header) const
    {
        return File::combinePath(nativeSourceRoot(pkgRoot), header);
    }

    bool PackageLock::loadFile(const String& path, PackageLock& out)
    {
        out = PackageLock();
        String error;
        String text = readFileText(path, error);
        if (!error.isEmpty())
            return failLock(out, error);
        if (text.isEmpty())
            return failLock(out, String::format("'%s' is empty.", path.cstr()));
        return loadJson(text, out);
    }

    bool PackageLock::loadJson(const String& source, PackageLock& out)
    {
        out = PackageLock();
        HomNode root = JSON::parse(source);
        if (!root.isObject())
            return failLock(out, "eokas.lock is not valid JSON.");

        HomNode versionNode = root.get("lockVersion");
        if (!versionNode.isNumber())
            return failLock(out, "eokas.lock is missing required field 'lockVersion'.");
        out.lockVersion = (int)versionNode.asNumber();
        if (out.lockVersion != 1)
        {
            return failLock(out, String::format(
                "unsupported eokas.lock lockVersion %d.",
                out.lockVersion));
        }

        HomNode packagesNode = root.get("packages");
        if (packagesNode.isNull())
            return failLock(out, "eokas.lock is missing required field 'packages'.");
        if (!packagesNode.isArray())
            return failLock(out, "eokas.lock field 'packages' must be an array.");

        bool ok = true;
        packagesNode.foreach([&](const HomNode& item) {
            if (!ok)
                return;
            if (!item.isObject())
            {
                ok = failLock(out, "eokas.lock field 'packages' must contain objects.");
                return;
            }
            PackageLockEntry entry;
            HomNode obj = item;
            if (!readNonemptyString(obj.get("name"), entry.name))
            {
                ok = failLock(out, "eokas.lock package entry is missing required field 'name'.");
                return;
            }
            if (!readNonemptyString(obj.get("version"), entry.version))
            {
                ok = failLock(out, String::format(
                    "eokas.lock package '%s' is missing required field 'version'.",
                    entry.name.cstr()));
                return;
            }
            HomNode sourceNode = obj.get("source");
            if (!sourceNode.isObject())
            {
                ok = failLock(out, String::format(
                    "eokas.lock package '%s' is missing required field 'source'.",
                    entry.name.cstr()));
                return;
            }
            if (!readNonemptyString(sourceNode.get("path"), entry.path))
            {
                ok = failLock(out, String::format(
                    "eokas.lock package '%s' source.path must be a non-empty string.",
                    entry.name.cstr()));
                return;
            }
            out.packages.push_back(entry);
        });
        return ok;
    }

    String jsonEscape(const String& value)
    {
        String out;
        const char* p = value.cstr();
        for (size_t i = 0; p != nullptr && p[i] != '\0'; i++)
        {
            char c = p[i];
            if (c == '\\' || c == '"')
            {
                out += '\\';
                out += String::format("%c", c);
            }
            else
                out += String::format("%c", c);
        }
        return out;
    }

    bool PackageLock::saveFile(const String& path, const PackageLock& lock, String& error)
    {
        String text = String::format("{\n  \"lockVersion\": %d,\n  \"packages\": [", lock.lockVersion);
        for (size_t i = 0; i < lock.packages.size(); i++)
        {
            if (i > 0)
                text += ",";
            const PackageLockEntry& entry = lock.packages[i];
            text += String::format(
                "\n    {\n      \"name\": \"%s\",\n      \"version\": \"%s\",\n      \"source\": { \"path\": \"%s\" }\n    }",
                jsonEscape(entry.name).cstr(),
                jsonEscape(entry.version).cstr(),
                jsonEscape(entry.path).cstr());
        }
        text += "\n  ]\n}\n";
        if (!File::writeText(path, text))
        {
            error = String::format("failed to write '%s'.", path.cstr());
            return false;
        }
        return true;
    }

    PackageLock PackageLock::fromDeps(const PackageManifest& pkg, const String& pkgRoot, String& error)
    {
        PackageLock lock;
        lock.lockVersion = 1;
        for (const PackageDep& dep : pkg.dependencies)
        {
            String depRoot = File::absolutePath(File::combinePath(pkgRoot, dep.path));
            PackageManifest depPkg;
            if (!PackageManifest::loadFile(File::combinePath(depRoot, "eokas.pkg"), depPkg))
            {
                error = String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr());
                lock.error = error;
                return lock;
            }
            PackageLockEntry entry;
            entry.name = dep.name;
            entry.version = depPkg.version;
            entry.path = dep.path;
            lock.packages.push_back(entry);
        }
        return lock;
    }

    bool PackageLock::matches(const PackageManifest& pkg, const String& pkgRoot, String& error) const
    {
        PackageLock expected = fromDeps(pkg, pkgRoot, error);
        if (!error.isEmpty())
            return false;
        if (lockVersion != expected.lockVersion)
        {
            error = String::format(
                "eokas.lock lockVersion %d does not match expected %d.",
                lockVersion, expected.lockVersion);
            return false;
        }
        if (packages.size() != expected.packages.size())
        {
            error = "eokas.lock does not match path dependencies in eokas.pkg.";
            return false;
        }
        for (const PackageLockEntry& want : expected.packages)
        {
            bool found = false;
            for (const PackageLockEntry& have : packages)
            {
                if (have.name != want.name)
                    continue;
                found = true;
                if (have.version != want.version || have.path != want.path)
                {
                    error = String::format(
                        "eokas.lock entry '%s' does not match eokas.pkg (expected version '%s' path '%s').",
                        want.name.cstr(), want.version.cstr(), want.path.cstr());
                    return false;
                }
                break;
            }
            if (!found)
            {
                error = String::format("eokas.lock is missing dependency '%s'.", want.name.cstr());
                return false;
            }
        }
        return true;
    }
}
