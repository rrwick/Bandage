#!/bin/bash
# Build an ad hoc signed universal app and ZIP from this checkout.
# Requires Xcode and a universal Qt kit. Each run keeps its own shadow build.
set -euo pipefail

repo=$(cd "$(dirname "$0")/.." && pwd)
qt=${QT_ROOT:-"$HOME/Qt/6.12.1/macos"}
qmake="$qt/bin/qmake"
plugins=$("$qmake" -query QT_INSTALL_PLUGINS)
mkdir -p "$repo/build"
work=$(mktemp -d "$repo/build/mac-XXXXXXXX")
echo "Building in $work"
cd "$work"
"$qmake" "$repo/Bandage.pro" CONFIG+=release "QMAKE_APPLE_DEVICE_ARCHS=arm64 x86_64"
make -s -j"${JOBS:-8}" >build.log 2>&1 || { tail -40 build.log >&2; exit 1; }

app=Bandage.app
contents=$app/Contents
exe=$contents/MacOS/Bandage
plist=$contents/Info.plist
version=$(plutil -extract CFBundleShortVersionString raw "$plist")
minimum=$(plutil -extract LSMinimumSystemVersion raw "$plist")
echo "Bandage $version, Qt $("$qmake" -query QT_VERSION), macOS $minimum or later"

# Stage plugins before deployment so macdeployqt fixes their dependencies and
# signs them too. Automatic selection misses minimal and pulls in the virtual
# keyboard (Qt Quick and QML). See program/main.cpp for platform selection.
for plugin in platforms/libq{cocoa,minimal,offscreen}.dylib \
              styles/libqmacstyle.dylib imageformats/libq{jpeg,svg}.dylib \
              iconengines/libqsvgicon.dylib; do
    mkdir -p "$contents/PlugIns/${plugin%/*}"
    cp "$plugins/$plugin" "$contents/PlugIns/$plugin"
done
"$qt/bin/macdeployqt" "$app" -no-plugins -codesign=-
codesign --verify --deep --strict "$app"

# Check both slices, including the run paths that can point back to the Qt kit.
for binary in "$exe" "$contents"/Frameworks/*.framework/Versions/A/Qt* "$contents"/PlugIns/*/*.dylib; do
    echo "Checking $binary"
    otool -arch arm64 -arch x86_64 -l "$binary" | awk -v target="$minimum" '
        $1 == "minos" && $2 == target { matches++ }
        $1 == "name" || $1 == "path" {
            if ($2 !~ /^(@rpath|@loader_path|@executable_path|\/System\/Library|\/usr\/lib)\//) {
                print "Unexpected dependency or search path:", $2
                failed = 1
            }
        }
        END {
            if (matches != 2) {
                print "Expected macOS", target, "for both architectures"
                failed = 1
            }
            exit failed
        }'
done

unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_QPA_PLATFORM
if [[ $(plutil -extract CFBundleVersion raw "$plist") != "$version" ||
      $("$exe" --version) != "Version: $version" ]]; then
    echo "Inconsistent Bandage versions" >&2
    exit 1
fi
"$exe" --help >/dev/null  # --version alone does not load the minimal plugin.

archive=Bandage-macOS-universal-v$version.zip
ditto -c -k --sequesterRsrc --keepParent "$app" "$archive"
du -sh "$app" "$archive"
echo "Created $work/$archive"
