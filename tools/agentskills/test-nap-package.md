---
name: test-nap-package
description: |
  Package any nap app target as an app bundle with package_app.sh and verify the bundle works and is self-contained. First checks the target really is an app (its source dir contains app.json). Triggers on "test a package for <target>" or simply "package <target>".
---

# Skill: test-nap-package

# Package a nap app and verify the bundle

Build an app bundle from a nap app target with `package_app.sh` (nap root, e.g. ~/Documents/GitHub/nap), run it, and prove the bundle is self-contained.

## 0. Check the target is an app

Do this BEFORE anything else. Find the target's source directory (search `apps/*/` and `modules/*/demo/*/` and any other module app dirs for a directory named `<target>`). The target is an app only if that directory contains `app.json`.

```
ls <target_source_dir>/app.json   # must exist
```

If it does not exist, the target is not an app (a module, a library or a typo) and packaging will not produce a working bundle: stop and tell the person, naming the directory you checked. Also confirm the target's build products exist in the chosen build dir (`<build>/bin/<target>` plus `<build>/bin/<target>.json`, which package_app.sh reads the app Title and Version from); if the target has not been built yet, build it first.

## 1. Package

Run from the nap root. Always pass a build dir with `-b`; the default dir is `build` and package_app.sh DELETES it when it finishes, which would destroy the main build tree:

```
export PATH=/opt/homebrew/bin:$PATH
sh package_app.sh <target> -b cmake_build_debug
```

- `PATH` must include /opt/homebrew/bin: the script needs `jq`, which lives there but is often not on the shell's PATH.
- `-b <dir>` names the build directory. Reuse an existing dir (package_app.sh reconfigures it to RELEASE and rebuilds incrementally) or create one first with `cmake -S . -B <dir> -DCMAKE_BUILD_TYPE=Debug`.
- Output lands in `install/<App Title>.app` (title from `bin/<target>.json`, not the target name). Removing a previous bundle is the script's own "Cleaning previous install output" step; do not do it manually.
- Takes several minutes (it rebuilds the target in release). Run in the background and poll the log with `tail -3`; expect exit=0.

## 2. Run the bundle for 10 seconds

Run the executable with the bundle's Resources as working directory:

```
cd <nap>/install/<App>.app/Contents/Resources
nohup ../MacOS/<target> > /tmp/bundle_run.log 2>&1 &
sleep 10
grep -icE "error|critical" /tmp/bundle_run.log   # expect 0
pkill -x <target>
```

Check the log for the app's own successful startup lines (resource loading, window creation). Optionally capture proof with two displays: `screencapture -x /tmp/a_ext.png /tmp/a_ret.png` (always TWO file args; a single file only captures the main display). Stage with device_stage_files and view to confirm the window rendered.

## 3. Audit dependencies

Collect every Mach-O file in the bundle, then check each one's load commands:

```
cd <nap>/install/<App>.app
find . -type f -exec sh -c 'file "$1" | grep -q "Mach-O" && echo "$1"' _ {} \; | sort > /tmp/machos.txt
wc -l < /tmp/machos.txt
while read f; do
  otool -L "$f" | tail -n +2 | awk 'NF>2{print $1}' \
    | grep -v '^@' | grep -v '^/System/Library' | grep -v '^/usr/lib' \
    | sed "s|^|$f: |"
done < /tmp/machos.txt
```

Pass criteria:

- Every dependency is `@rpath/...`, `@loader_path/...`, `@executable_path/...`, `/System/Library/...` or `/usr/lib/...`. Anything else (`/opt/homebrew`, `/usr/local`, `/Users/...`, bare names) is an external dependency: FAIL.
- `tail -n +2` skips only the filename line; the install-name ID line stays. An entry matching the file's own path is a known, harmless self-reference some NAP-shipped thirdparty dylibs carry (it resolves to the already-loaded image at runtime); do not fail the audit on it, but distinguish it from a real dep (verify with `otool -D <file>` and `otool -L <file>`).
- Verify rpaths on the executable: `otool -l Contents/MacOS/<target> | grep -A2 LC_RPATH` shows `@executable_path/lib/`, which is what resolves the `@rpath/...` references of the bundled module dylibs. Module dylibs themselves correctly carry no rpath of their own.

If a flagged dep points at /opt/homebrew or /usr/local, a vendored thirdparty library was built against a system copy instead of nap's own. Fix the prebuilt library by rebuilding it with the right CMake cache pins (pin the exact include and library variables for the dependency so find_package cannot fall back to a system copy), update the module's prebuilt dir, repackage and re-audit.

## 4. Report

State: bundle path, run result (errors count, what the app logged, screens if captured), audit result (number of Mach-O files, any external deps found or clean, rpaths), and any pre-existing quirks (self-references) separately from regressions.
