#!/bin/bash
# Build a universal app and ZIP from this checkout.
# Requires Xcode and a universal Qt kit. Each run keeps its own shadow build.
set -euo pipefail

usage() {
    echo "Usage: $0 [--sign | --notarise]"
    echo "  Default       Ad hoc signature, no signing configuration needed"
    echo "  --sign        Developer ID and secure timestamp, no submission"
    echo "  --notarise    Sign, submit to Apple and staple before packaging"
}

fail() {
    echo "$*" >&2
    exit 1
}

mode=${1-}
if (( $# > 1 )); then usage >&2; exit 2; fi
case "$mode" in
    "") signing=-codesign=- ;;
    --sign|--notarise)
        # Read only these two quoted settings. Never execute the config file.
        config="$HOME/.config/bandage/macos-signing.conf"
        [[ -r $config ]] || fail "Missing signing configuration: $config"
        identity=$(sed -n 's/^macos_signing_identity="\([^"]*\)"$/\1/p' "$config")
        profile=$(sed -n 's/^macos_notary_profile="\([^"]*\)"$/\1/p' "$config")
        [[ $identity == "Developer ID Application: "?* && $identity != *$'\n'* ]] ||
            fail "Invalid macos_signing_identity in $config"
        [[ -n $profile && $profile != *$'\n'* ]] || fail "Invalid macos_notary_profile in $config"
        signing="-sign-for-notarization=$identity"
        ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

repo=$(cd "$(dirname "$0")/.." && pwd)
qt=${QT_ROOT:-"$HOME/Qt/6.12.1/macos"}
qmake="$qt/bin/qmake"
plugins=$("$qmake" -query QT_INSTALL_PLUGINS)
mkdir -p "$repo/build"
work=$(mktemp -d "$repo/build/mac-XXXXXXXX")
echo "Building in $work"
cd "$work"
"$qmake" "$repo/Bandage.pro" CONFIG+=release "QMAKE_APPLE_DEVICE_ARCHS=arm64 x86_64"
run_make() {
    make -s "$@" >>build.log 2>&1 || { tail -40 build.log >&2; exit 1; }
}

# Xcode's ibtoold can keep parallel make's jobserver pipes open after linking.
# Compile the Xcode 26+ icon before starting the parallel build.
icon=Bandage.app/Contents/Resources/Assets.car
if grep -Fq "$icon:" Makefile; then run_make -j1 "$icon"; fi
run_make -j"${JOBS:-8}"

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
"$qt/bin/macdeployqt" "$app" -no-plugins "$signing"
codesign --verify --deep --strict --all-architectures "$app"

# Check both slices, including the run paths that can point back to the Qt kit.
for binary in "$exe" "$contents"/Frameworks/*.framework/Versions/A/Qt* "$contents"/PlugIns/*/*.dylib; do
    echo "Checking $binary"
    # A valid ad hoc signature can also pass codesign --verify.
    for arch in arm64 x86_64; do
        signature=$(codesign -dv --verbose=4 --arch "$arch" "$binary" 2>&1)
        if [[ -z $mode ]]; then
            [[ $signature == *Signature=adhoc* ]] || fail "Expected ad hoc signature ($arch)"
        else
            grep -Fxq "Authority=$identity" <<<"$signature" || fail "Wrong signing identity ($arch)"
            grep -q '^Timestamp=' <<<"$signature" || fail "Missing secure timestamp ($arch)"
            grep -q '^CodeDirectory .*runtime' <<<"$signature" || fail "Missing hardened runtime ($arch)"
        fi
    done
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

if [[ $mode == --notarise ]]; then
    # Keep the submission separate. Only the stapled app goes in the final ZIP.
    ditto -c -k --sequesterRsrc --keepParent "$app" submission.zip
    echo "Submitting to Apple. Results will be saved in $work"
    result=0
    xcrun notarytool submit submission.zip --keychain-profile "$profile" \
        --wait --output-format json >submission.json || result=$?
    id=$(plutil -extract id raw submission.json) || fail "No submission ID. Check submission.json"
    echo "Notarisation submission $id"
    xcrun notarytool log "$id" notary-log.json --keychain-profile "$profile"
    status=$(plutil -extract status raw submission.json)
    [[ $result == 0 && $status == Accepted ]] || fail "Notarisation: $status. Check notary-log.json"
    xcrun stapler staple "$app"
    xcrun stapler validate "$app"
fi

archive=Bandage-macOS-universal-v$version.zip
ditto -c -k --sequesterRsrc --keepParent "$app" "$archive"
ditto -x -k "$archive" unpacked
codesign --verify --deep --strict --all-architectures "unpacked/$app"
if [[ $mode == --notarise ]]; then
    xcrun stapler validate "unpacked/$app"
    syspolicy_check distribution "unpacked/$app"
fi
du -sh "$app" "$archive"
echo "Created $work/$archive"
