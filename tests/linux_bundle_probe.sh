#!/usr/bin/env bash
# Run inside the target container before installing any test tools. Use a
# fresh working directory for each pass so missing files cannot look successful.
set -euo pipefail
root=$(realpath "${1:?Pass the unpacked Bandage directory}")
scope=${2:-full}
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

# Keep going after each failure. A stock container may lack even libGL.
check() {
    local name=$1 expected=$2 status=0
    shift 2
    timeout 30 "$app" "$@" >"$name.out" 2>"$name.err" || status=$?
    echo "$name: exit $status (expected $expected)"
    if [[ $status != "$expected" ]]; then
        head -n 8 "$name.err"
        failed=1
    fi
}
printf 'S\tB8go\t*\tLN:i:800\tKC:i:10000\n' >node.gfa
check version 0 --version
check help 0 --help
check info 0 info node.gfa --tsv
grep -q '^Version: ' version.out || failed=1
grep -q 'Usage:' help.out || failed=1
grep -Fq $'node.gfa\t1\t0\t0\t0\t800\t' info.out || failed=1

# Qt also lists plugins it discovers but never loads. Require the load itself.
check_load() {
    if ! grep -F "\"$root/plugins/$2\" loaded library" "$1.err"; then
        echo "Did not see the packaged $2 load in $1"
        failed=1
    fi
}
style=(--width 560 --nodelen 75000 --colour uniform --unicolpos '#cccccc' --outline 0 --fontsize 18)
for ext in png jpg svg; do
    QT_DEBUG_PLUGINS=1 check "plain-$ext" 0 image node.gfa "plain.$ext" "${style[@]}"
    QT_DEBUG_PLUGINS=1 check "labels-$ext" 0 image node.gfa "labels.$ext" "${style[@]}" --names --lengths --depth
    if [[ ! -s plain.$ext || ! -s labels.$ext ]]; then failed=1; fi
    check_load "plain-$ext" platforms/libqoffscreen.so
    check_load "labels-$ext" platforms/libqoffscreen.so
done
check_load plain-jpg imageformats/libqjpeg.so
check_load labels-jpg imageformats/libqjpeg.so
if ! grep -Eq '<path .*d="[^"]*C' labels.svg; then
    echo "No glyph curves in labels.svg"
    failed=1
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
