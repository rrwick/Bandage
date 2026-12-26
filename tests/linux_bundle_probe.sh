#!/usr/bin/env bash
# Run inside the target container before installing any test tools. Use a
# fresh working directory for each pass so missing files cannot look successful.
set -euo pipefail
root=$(realpath "${1:?Pass the unpacked Bandage directory}")
scope=${2:?Pass headless or full}
version=${3:?Pass the archive version}
app=$root/Bandage
unset DISPLAY WAYLAND_DISPLAY WAYLAND_SOCKET XDG_SESSION_TYPE QT_QPA_PLATFORM
unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH LD_LIBRARY_PATH
export XDG_RUNTIME_DIR=$PWD/runtime
mkdir -m 700 "$XDG_RUNTIME_DIR"
ulimit -c 0
failed=0
cat /etc/os-release
# Read the whole banner so ldd can't get SIGPIPE under pipefail.
ldd --version | sed -n '1p'

# ldd follows indirect dependencies. Only stock and desktop should audit
# plugins that a headless process never loads.
case $scope in
    headless)
        objects=("$root/bin/Bandage" "$root/plugins/platforms/libqoffscreen.so"
                 "$root/plugins/imageformats/libqjpeg.so") ;;
    full)
        objects=("$root/bin/Bandage" "$root"/lib/* "$root"/plugins/*/*.so)
        for plugin in libqxcb.so libqwayland.so; do
            if [[ ! -f $root/plugins/platforms/$plugin ]]; then
                echo "Missing desktop plugin: $plugin"
                failed=1
            fi
        done ;;
    *) echo "Unknown probe scope: $scope" >&2; exit 2 ;;
esac
for file in "${objects[@]}"; do
    echo "== ${file#"$root"/} ==" >>dependencies.log
    ldd "$file" >>dependencies.log 2>&1 || failed=1
done
if grep 'not found' dependencies.log | sort -u; then failed=1; fi
if grep -E 'lib(Qt6|icu).* =>' dependencies.log | grep -Fv "=> $root/" | sort -u; then
    echo "Qt or ICU libraries missing from the bundle"
    failed=1
fi

source "$(dirname "$0")/linux_rendering.sh"
prepare_sample
check version 0 --version
check help 0 --help
check info 0 info node.gfa --tsv
if [[ $(cat version.out) != "Version: $version" ]]; then
    echo "Expected archive version $version, got $(cat version.out)"
    failed=1
fi
grep -q 'Usage:' help.out || failed=1
grep -Fq $'node.gfa\t1\t0\t0\t0\t800\t' info.out || failed=1

render_samples offscreen

# The headless suite also uses minimal to exercise missing font handling.
# Keep this out of the reduced, three-object dependency check.
if [[ $scope == full ]]; then
    QT_DEBUG_PLUGINS=1 QT_QPA_PLATFORM=minimal check minimal 0 --help
    check_load minimal platforms/libqminimal.so
fi

# A runtime package may bring in fonts transitively. Hide all font directories
# explicitly and verify both the failure and the unlabelled success case.
echo '<fontconfig><dir>/nonexistent</dir></fontconfig>' >empty.conf
FONTCONFIG_FILE=$PWD/empty.conf check no-font 1 image node.gfa missing.png "${style[@]}" --names
grep -Fq 'No usable font' no-font.err || failed=1
[[ ! -e missing.png ]] || failed=1
FONTCONFIG_FILE=$PWD/empty.conf check no-font-plain 0 image node.gfa no-font-plain.png "${style[@]}"
[[ -s no-font-plain.png ]] || failed=1
exit "$failed"
