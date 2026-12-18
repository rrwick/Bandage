#!/usr/bin/env bash
# Run inside the target container before installing any test tools. Use a
# fresh working directory for each pass so missing files cannot look successful.
set -euo pipefail
root=$(realpath "${1:?Pass the unpacked Bandage directory}")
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

# Include plugins that are never loaded by headless commands, e.g. XCB.
for file in "$root/bin/Bandage" "$root"/lib/* "$root"/plugins/*/*.so; do
    echo "== ${file#"$root"/} ==" >>dependencies.log
    ldd "$file" >>dependencies.log 2>&1 || failed=1
done
if grep 'not found' dependencies.log | sort -u; then failed=1; fi
if grep 'libQt6.* =>' dependencies.log | grep -Fv "=> $root/" | sort -u; then
    echo "Qt libraries missing from the bundle"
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

style=(--width 560 --nodelen 75000 --colour uniform --fontsize 18)
for ext in png jpg svg; do
    check "plain-$ext" 0 image node.gfa "plain.$ext" "${style[@]}"
    QT_DEBUG_PLUGINS=1 check "labels-$ext" 0 image node.gfa "labels.$ext" "${style[@]}" --names --lengths --depth
    if [[ ! -s plain.$ext || ! -s labels.$ext ]]; then failed=1; fi
done
# Qt also lists plugins it discovers but never loads. Check the load itself.
for plugin in platforms/libqoffscreen.so imageformats/libqjpeg.so; do
    if ! grep -F "$root/plugins/$plugin" labels-jpg.err | grep -F ' loaded library'; then
        echo "Did not see the packaged $plugin load"
        failed=1
    fi
done

# A runtime package may bring in fonts transitively. Hide all font directories
# explicitly and verify both the failure and the unlabelled success case.
echo '<fontconfig><dir>/nonexistent</dir></fontconfig>' >empty.conf
FONTCONFIG_FILE=$PWD/empty.conf check no-font 1 image node.gfa missing.png "${style[@]}" --names
grep -Fq 'No usable font' no-font.err || failed=1
[[ ! -e missing.png ]] || failed=1
FONTCONFIG_FILE=$PWD/empty.conf check no-font-plain 0 image node.gfa no-font-plain.png "${style[@]}"
[[ -s no-font-plain.png ]] || failed=1
exit "$failed"
