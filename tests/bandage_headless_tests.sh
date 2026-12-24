#!/usr/bin/env bash
# Linux only. Exercise the installed plugins and Bandage's own platform choice.
set -eu
bandage=$(realpath "${1:?Usage: bash tests/bandage_headless_tests.sh /path/to/Bandage [/path/to/probe ...]}")
shift
fixtures=$(cd "$(dirname "$0")" && pwd)
# Keep the suite's exports and diagnostics for packaging runs, even on failure.
if [[ -n ${BANDAGE_TEST_ARTIFACTS:-} ]]; then
    work=$BANDAGE_TEST_ARTIFACTS/headless
    mkdir -m 700 "$work"
else
    work=$(mktemp -d)
    work=$(cd "$work" && pwd)
    trap 'cd / && rm -rf "$work"' EXIT
fi
trap 'echo "Headless check failed on line $LINENO" >&2' ERR
cd "$work"
unset DISPLAY WAYLAND_DISPLAY WAYLAND_SOCKET XDG_SESSION_TYPE QT_QPA_PLATFORM
export XDG_RUNTIME_DIR=$PWD
exec </dev/null
ulimit -c 0

run() {
    timeout 30 "$bandage" "$@"
}

expect_error() {
    local message=$1 status=0
    shift
    run "$@" >stdout 2>stderr || status=$?
    [[ $status == 1 && ! -s stdout ]] && grep -Fq "$message" stderr || {
        echo "Expected exit 1 and '$message' for Bandage $* (got $status)" >&2
        cat stdout stderr >&2
        exit 1
    }
}

echo "Checking help, version and GUI diagnostics"
run --help >help
grep -Fq 'Usage:    Bandage' help
run --helpall >all
grep -Fq -- '--fontsize' all
run load --help >load
grep -Fq 'Bandage load' load
run image --names --helpall >image
grep -Fq -- '--fontsize' image
version=$(run --version)
[[ $version == 'Version: '?* ]]
for alias in -v -version --version; do
    # Version requests must work even when Qt cannot initialise a platform.
    [[ $(QT_QPA_PLATFORM=nonexistent run load "$alias") == "$version" ]]
done
expect_error 'GUI requires a display'
expect_error 'GUI requires a display' --names
expect_error 'GUI requires a display' load "$fixtures/test.fastg"

echo "Checking graph commands"
run reduce "$fixtures/test.fastg" reduced --scope aroundnodes --nodes 1 --distance 0
run info reduced.gfa --tsv >info
grep -q $'^reduced.gfa\t1\t0\t0\t0\t6070\t' info
run querypaths "$fixtures/test_query_paths.gfa" "$fixtures/test_query_paths.fasta" paths
grep -Fq $'query1\t(9501) 1+, 4+ (500)\t1000\t' paths.tsv

echo "Checking raster and SVG glyphs"
printf 'S\tB8go\t*\tLN:i:800\tKC:i:10000\n' >node.gfa
style=(--width 560 --nodelen 75000 --colour uniform --unicolpos '#cccccc' --outline 0 --fontsize 18)
convert=convert
if command -v magick >/dev/null; then convert=magick; fi

# On this light, straight node only the letters have enclosed light regions.
# Flood the exterior black. Missing text and solid rectangles both leave zero.
check_glyphs() {
    local actual
    actual=$("$convert" "$1" -colorspace Gray -threshold 50% -fill black \
        -draw 'color 0,0 floodfill' -alpha off -format '%[fx:mean*w*h>50]' info:)
    if [[ $actual != "$2" ]]; then
        echo "Glyph check failed for $1 (expected $2, got $actual)" >&2
        exit 1
    fi
}
run image node.gfa plain.png "${style[@]}"
check_glyphs plain.png 0
run image node.gfa names.png "${style[@]}" --names
check_glyphs names.png 1
run image node.gfa labels.jpg "${style[@]}" --lengths --depth
check_glyphs labels.jpg 1
# Stale display variables should never send a CLI export through X11 or Wayland.
DISPLAY=:798 WAYLAND_DISPLAY=missing run image node.gfa labels.svg "${style[@]}" --names --lengths --depth
# The straight node and placeholder boxes have no cubic curves.
grep -Eq '<path .*d="[^"]*C' labels.svg
run image "$fixtures/test_query_paths.gfa" hits.svg --query "$fixtures/test_query_paths.fasta" \
    --blasthits --textcol '#123abc'
grep -iq 'fill="#123abc"' hits.svg

echo "Checking missing font support and explicit platform selection"
cp names.png existing.png
QT_QPA_PLATFORM=minimal expect_error 'No usable font' image node.gfa existing.png --names
cmp names.png existing.png
printf '<fontconfig><dir>%s</dir></fontconfig>\n' "$PWD/empty" >empty.conf
FONTCONFIG_FILE=$PWD/empty.conf expect_error 'No usable font' image node.gfa missing.svg --lengths
[[ ! -e missing.svg ]]
FONTCONFIG_FILE=$PWD/empty.conf run image node.gfa unlabelled.png --width 560
[[ -s unlabelled.png ]]

# Packaging runs can now inspect images saved before installing test tools.
for probe in "$@"; do
    echo "Checking glyphs in $probe"
    for ext in png jpg; do
        check_glyphs "$probe/plain.$ext" 0
        check_glyphs "$probe/labels.$ext" 1
    done
done
echo "Headless checks passed"
