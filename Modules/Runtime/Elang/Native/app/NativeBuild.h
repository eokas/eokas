#ifndef _EOKAS_ELANG_NATIVE_BUILD_H_
#define _EOKAS_ELANG_NATIVE_BUILD_H_

#include "../pkg/Package.h"

#include <vector>

namespace eokas
{
    struct NativeArtifact
    {
        String linkFile = "";
        String runtimeFile = "";
        std::vector<String> linkClosure = {};
    };

    // Compiles and links one package's Native/ tree.
    // No source files: a library succeeds with linkClosure equal to extraLink and no library file;
    // a pure native executable fails. Does not build dependencies.
    bool buildNative(
        const PackageManifest& pkg,
        const String& pkgRoot,
        const String& outDir,
        PackageTargetKind linkKind,
        const std::vector<String>& includeDirs,
        const std::vector<String>& extraLink,
        NativeArtifact& artifact,
        String& error);

    // Copies a dynamic library into destDir. Static libraries and executables are left in place.
    bool copyDynamicRuntime(
        const NativeArtifact& artifact,
        PackageTargetKind kind,
        const String& destDir,
        String& error);
}

#endif //_EOKAS_ELANG_NATIVE_BUILD_H_
