---
name: create-nap-importlib
description: |
  Create or complete a prebuilt import library inside a nap module's thirdparty directory from an upstream source checkout: folder and platform/arch structure, thirdparty CMakeLists, module_extra.cmake wiring, building and copying the prebuilt binaries, verifying a dependent build, and finishing with test-nap-package. Triggers on "create a thirdparty import library for <lib> in <module>", "import <lib> as thirdparty in <module>".
---

# Skill: create-nap-importlib

# Create a nap thirdparty import library

Create or complete a prebuilt import library inside a nap module's `thirdparty/` directory, so the module consumes the library the way nap modules consume vendored thirdparty packages (the pattern used by napfont's bundled library and any module that follows it). Works from the module's own source checkout of the upstream library. Do not name specific libraries; this applies to any of them.

## 1. Folder layout

Under `<module>/thirdparty/<libname>/` create:

```
thirdparty/<libname>/
  source/            # the upstream library sources (git clone, then remove .git and .github)
  <platform>/<arch>/
    bin/             # static libraries (APPLE: lib<name>.a; WIN32: <name>.lib)
    lib/             # shared libraries (APPLE: lib<name>.dylib + headers' implib; WIN32: lib/Release)
    include/         # headers, nested exactly as the source's #include statements expect
  CMakeLists.txt
  README.md
```

- `<platform>` is `NAP_THIRDPARTY_PLATFORM_DIR` ("macos", "msvc", "linux", ...); `<arch>` is `ARCH` ("universal" on macOS).
- Headers go under `include/` with the same nesting the library's own includes use: if sources write `#include <SomeLib/Core/Header.h>`, headers live at `include/SomeLib/Core/Header.h`.
- Copy the library's LICENSE into the tree and reference it with `add_license(<lib> ...)` in module_extra.cmake.

## 2. thirdparty CMakeLists.txt

Model it on the existing thirdparty import-lib CMakeLists of any nap module (they all follow this shape):

```cmake
include(${NAP_ROOT}/cmake/nap_utilities.cmake)
project(<libname>)
set(platform_dir ${CMAKE_CURRENT_SOURCE_DIR}/${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})
set(include_dir ${platform_dir}/include)
if (APPLE)
    set(lib_dir ${platform_dir}/lib)
    set(implib ${lib_dir}/${implib_prefix}${PROJECT_NAME}${implib_suffix})
    set(dll ${lib_dir}/${dll_prefix}${PROJECT_NAME}${dll_suffix})
    set(bin_dir ${platform_dir}/bin)
    set(static_lib ${bin_dir}/lib${PROJECT_NAME}.a)
    add_static_import_library(${PROJECT_NAME}${static_suffix} ${static_lib} ${include_dir})
    add_import_library(${PROJECT_NAME} ${implib} ${dll} ${include_dir})
elseif (WIN32)
    # lib/Release holds the implib and dll on Windows; order: import then static
else ()
    # linux: lib_dir lib, import library; static target may alias the dynamic one
endif ()
```

The `implib_prefix`/`implib_suffix`/`dll_prefix`/`dll_suffix` variables are set by nap's cmake utilities per platform (APPLE: "lib"/".dylib"). On APPLE, `add_import_library` runs `install_name_tool -id @rpath/<name>` and codesigns the dylib itself.

## 3. Wire it into the module

In the module's `module_extra.cmake` (NOT the module CMakeLists, which stays a one-line `include(${NAP_ROOT}/cmake/nap_module.cmake)`):

```cmake
add_subdirectory(thirdparty/<libname>)
target_link_import_library(${PROJECT_NAME} <libname>)
target_link_import_library(${static_target} <libname>${static_suffix})
```

Ordering matters: nap_module.cmake includes module_extra.cmake before the module's own link statements run, so `add_subdirectory` MUST be in module_extra.cmake. Putting it in the module CMakeLists fails with "Library dependency <libname> not found". If the module's own CMakeLists is not the one-liner yet, this is the moment to make it one.

If the library depends on other vendored libraries, link those too, and pin the CMake cache variables of every dependency to nap's own copies when building (step 4) so nothing resolves to a system/homebrew install.

## 4. Build the prebuilt binaries

Configure a build of the upstream source (out-of-source, e.g. in a scratch build dir under source/ or /tmp), then build both shared and static variants and copy:

- shared library → `<platform>/<arch>/lib/`
- static library → `<platform>/<arch>/bin/`
- headers → `<platform>/<arch>/include/` (nested as in step 1)

Pin dependencies to nap's own vendored copies: a plain `-D<DEP>_DIR=<path>` is often NOT enough; find_package still falls back to system copies. Pin the exact cache variables it actually consumes, typically all of: `<DEP>_INCLUDE_DIR_<variant>` (each include sub-var), `<DEP>_INCLUDE_DIR` if present, and `<DEP>_LIBRARY_RELEASE` (and `_LIBRARY_DEBUG` where used). Verify no system leak: `otool -L` on the built dylib must show only `@rpath/...` for vendored deps, never `/opt/homebrew`, `/usr/local` or `/Users/...`.

## 5. Test building from source

Regenerate cmake and build a demo or app that uses the module from a fresh build directory, to prove the import library resolves and links:

```
cmake -S . -B <fresh_build_dir> -DCMAKE_BUILD_TYPE=Debug
cmake --build <fresh_build_dir> --target <dependent_demo>
```

Expect a clean build. Failures here usually mean the ordering issue of step 3 or a missing static-variant target.

## 6. If the structure already exists

When `thirdparty/<libname>/<platform>/<arch>/` already exists, do not assume it is complete. Check for the current platform and architecture that both include headers and lib/bin binaries are present and current (headers match the source's version, `otool -L` shows no system leaks for vendored deps). Anything missing or stale: rebuild that piece from `source/` per step 4 and add it, leaving the rest of the tree untouched.

## 7. Verify the bundle

Finish by invoking the `test-nap-package` skill on a demo or test app that depends on the module importing the library: package it, run it, and audit the bundle so the new library is proven self-contained.
