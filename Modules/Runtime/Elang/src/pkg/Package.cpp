#include "Package.h"
#include "Base/Json.h"
#include "Base/IO.h"
#include "Base/Memory.h"

namespace eokas
{
    namespace
    {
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
        }

        if (!parse_modules(root.get("modules"), out))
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
