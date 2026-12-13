#ifndef _EOKAS_ELANG_PACKAGE_GRAPH_H_
#define _EOKAS_ELANG_PACKAGE_GRAPH_H_

#include "../pkg/Package.h"

#include <vector>

namespace eokas
{
    // A library package reachable from the root. The root itself is not included.
    // Order is postorder: a package follows the dependencies it expands.
    struct ResolvedPackage
    {
        String root = "";
        PackageManifest manifest;
    };

    // Expands the root's dependencies and devDependencies.
    // Nested packages expand dependencies only.
    bool resolveLibraries(
        const String& pkgRoot,
        const PackageManifest& pkg,
        std::vector<ResolvedPackage>& out,
        String& error);
}

#endif //_EOKAS_ELANG_PACKAGE_GRAPH_H_
