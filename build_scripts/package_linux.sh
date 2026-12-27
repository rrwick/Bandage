#!/usr/bin/env bash
# Package a release build using the same Qt kit that built it.
set -euo pipefail
export LC_ALL=C
repo=$(cd "$(dirname "$0")/.." && pwd)
app=${1:?Usage: package_linux.sh /path/to/Bandage output-directory}
out=${2:?Missing output directory}
qmake=${QMAKE:-qmake}
qtlib=$("$qmake" -query QT_INSTALL_LIBS)
plugins=$("$qmake" -query QT_INSTALL_PLUGINS)
prefix=$("$qmake" -query QT_INSTALL_PREFIX)
qt_version=$("$qmake" -query QT_VERSION)
version=$(awk '$1 == "VERSION" && $2 == "=" {print $3}' "$repo/Bandage.pro")
if [[ ! $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Expected a single x.y.z VERSION in Bandage.pro" >&2
    exit 1
fi
revision=${GITHUB_SHA:-$(git -C "$repo" rev-parse HEAD)}
name=Bandage-linux-$(uname -m)
archive=$name-v$version.tar.gz
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
root=$work/$name
mkdir -p "$root"/{bin,lib,licences} "$out"
install -m755 "$app" "$root/bin/Bandage"

# The kit's SPDX inventories cover whole modules. They omit the ICU notice
# and many licence texts for code compiled into Qt. On kit changes, review
# licences/qt_notices.py and take icu4c/LICENSE from the matching ICU release.
cp "$repo/COPYING" "$root/licences/Bandage-GPL-3.0.txt"
cp "$repo/ogdf/LICENSE.txt" "$root/licences/OGDF.txt"
cp "$prefix"/sbom/{qtbase,qtsvg,qtwayland}-"$qt_version".spdx "$root/licences/"
icu_version=$(awk '/^PackageName:/ {icu = ($2 == "ICU")}
                   icu && /^PackageVersion:/ {print $2; exit}' "$root/licences/qtbase-$qt_version.spdx")
cp "$repo/build_scripts/licences"/{NOTICE,"Qt-$qt_version-linux","ICU-$icu_version"}.txt "$root/licences/"
for notice in "$root"/licences/*; do
    [[ -s $notice ]] || { echo "Empty licence file: $notice" >&2; exit 1; }
done
cat >>"$root/licences/NOTICE.txt" <<EOF

Linux packaging

Bandage contributors set relative RUNPATHs on the bundled Qt $qt_version
and ICU $icu_version binaries with patchelf on $(date -u +%F).
EOF

cat >"$root/Bandage" <<'EOF'
#!/bin/sh
set -eu
root=$(dirname "$(readlink -f "$0")")
unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH
exec "$root/bin/Bandage" "$@"
EOF
chmod +x "$root/Bandage"
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' >"$root/bin/qt.conf"

# These are loaded at runtime and cannot be inferred from the executable.
shopt -s nullglob
for plugin in "$plugins"/platforms/libq{offscreen,minimal,xcb}.so \
              "$plugins"/imageformats/libqjpeg.so \
              "$plugins"/platforms/libqwayland*.so \
              "$plugins"/{wayland*,xcbglintegrations}/*.so; do
    install -Dm755 "$plugin" "$root/plugins/${plugin#"$plugins"/}"
done

# Follow DT_NEEDED from the executable and every plugin, including indirect
# dependencies. Copy Qt and its matching ICU only. Leave libc, drivers and
# other system libraries to the distribution. Use RUNPATH on each object so
# BLAST subprocesses do not inherit a modified LD_LIBRARY_PATH.
objects=("$root/bin/Bandage" "$root"/plugins/*/*.so)
for ((i=0; i<${#objects[@]}; ++i)); do
    file=${objects[i]}
    # The dynamic linker expands $ORIGIN at runtime.
    # shellcheck disable=SC2016
    case ${file#"$root"/} in
        bin/*)     rpath='$ORIGIN/../lib' ;;
        plugins/*) rpath='$ORIGIN/../../lib' ;;
        lib/*)     rpath='$ORIGIN' ;;
    esac
    patchelf --set-rpath "$rpath" "$file"
    needed=$(patchelf --print-needed "$file")
    for soname in $needed; do
        case $soname in
            libQt6*.so.*|libicu*.so.*)
                if [[ ! -e $root/lib/$soname ]]; then
                    install -m755 "$qtlib/$soname" "$root/lib/$soname"
                    objects+=("$root/lib/$soname")
                fi ;;
        esac
    done
done

# Exercise the staged launcher without the build kit's library path.
actual=$(unset LD_LIBRARY_PATH; "$root/Bandage" --version)
if [[ $actual != "Version: $version" ]]; then
    echo "Bandage.pro specifies $version but the package reports '$actual'" >&2
    exit 1
fi

# Record the highest required symbol versions per object, excluding versions
# defined by the object itself. A plugin can need a newer ABI than Bandage.
{
    echo "Bandage $version. Revision $revision"
    echo "Host runner ${ImageOS:-local} ${ImageVersion:-} ($(uname -m))"
    if [[ -n ${BUILD_IMAGE:-} ]]; then echo "Build container $BUILD_IMAGE"; fi
    grep '^PRETTY_NAME=' /etc/os-release
    echo "Qt $qt_version at $prefix"
    echo "qmake $(command -v "$qmake") ($("$qmake" -query QMAKE_XSPEC))"
    "${CXX:-c++}" --version | sed -n '1p'
    patchelf --version
    getconf GNU_LIBC_VERSION
    echo "Object GLIBC GLIBCXX CXXABI"
    for file in "${objects[@]}"; do
        printf '%s ' "${file#"$root"/}"
        readelf --version-info "$file" |
            sed -n '/Version needs section/,$s/.*Name: \(\(GLIBC\|GLIBCXX\|CXXABI\)_[0-9][0-9.]*\).*/\1/p' |
            sort -Vu | awk -F_ '
                BEGIN {v["GLIBC"]=v["GLIBCXX"]=v["CXXABI"]="-"}
                {v[$1]=$0}
                END {print v["GLIBC"],v["GLIBCXX"],v["CXXABI"]}'
    done
} | tee "$root/build-info.txt" "$out/build-info.txt"

tar -czf "$out/$archive" -C "$work" "$name"
(cd "$out" && sha256sum "$archive" | tee SHA256SUMS)
