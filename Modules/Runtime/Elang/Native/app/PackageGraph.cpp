#include "PackageGraph.h"

#include "Base/IO.h"

#include <set>

namespace eokas
{
    namespace
    {
        bool walkPackage(
            const String& root,
            const PackageManifest& manifest,
            std::set<String>& visiting,
            std::set<String>& visited,
            std::vector<ResolvedPackage>& out,
            String& error);

        bool walkDep(
            const PackageManifest& parent,
            const String& parentRoot,
            const PackageDep& dep,
            std::set<String>& visiting,
            std::set<String>& visited,
            std::vector<ResolvedPackage>& out,
            String& error)
        {
            String childRoot = File::absolutePath(File::combinePath(parentRoot, dep.path));
            String pkgPath = File::combinePath(childRoot, "eokas.pkg");
            if (!File::exists(pkgPath))
            {
                error = String::format(
                    "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                    dep.name.cstr(), dep.path.cstr());
                return false;
            }

            PackageManifest child;
            if (!PackageManifest::loadFile(pkgPath, child))
            {
                error = String::format("dependency '%s': %s", dep.name.cstr(), child.error.cstr());
                return false;
            }
            if (!child.isLibrary())
            {
                error = String::format(
                    "package '%s' cannot depend on executable package '%s'.",
                    parent.name.cstr(), child.name.cstr());
                return false;
            }
            if (!child.hasEokas() && !child.hasNative())
            {
                error = String::format("dependency '%s' has neither 'eokas' nor 'native'.", dep.name.cstr());
                return false;
            }
            if (!parent.hasEokas() && !child.hasNative())
            {
                error = String::format(
                    "native package '%s' can only depend on packages that contain 'native' (dependency '%s').",
                    parent.name.cstr(), dep.name.cstr());
                return false;
            }
            return walkPackage(childRoot, child, visiting, visited, out, error);
        }

        bool walkPackage(
            const String& root,
            const PackageManifest& manifest,
            std::set<String>& visiting,
            std::set<String>& visited,
            std::vector<ResolvedPackage>& out,
            String& error)
        {
            if (visited.find(root) != visited.end())
                return true;
            if (visiting.find(root) != visiting.end())
            {
                error = String::format("package '%s' has a cyclic dependency.", manifest.name.cstr());
                return false;
            }

            visiting.insert(root);
            for (const PackageDep& dep : manifest.dependencies)
            {
                if (!walkDep(manifest, root, dep, visiting, visited, out, error))
                {
                    visiting.erase(root);
                    return false;
                }
            }
            visiting.erase(root);
            visited.insert(root);

            ResolvedPackage node;
            node.root = root;
            node.manifest = manifest;
            out.push_back(node);
            return true;
        }
    }

    bool resolveLibraries(
        const String& pkgRoot,
        const PackageManifest& pkg,
        std::vector<ResolvedPackage>& out,
        String& error)
    {
        out.clear();
        String root = File::absolutePath(pkgRoot);
        std::set<String> visiting;
        std::set<String> visited;
        visiting.insert(root);

        for (const PackageDep& dep : pkg.dependencies)
        {
            if (!walkDep(pkg, root, dep, visiting, visited, out, error))
                return false;
        }
        for (const PackageDep& dep : pkg.devDependencies)
        {
            if (!walkDep(pkg, root, dep, visiting, visited, out, error))
                return false;
        }
        return true;
    }
}
