#!/usr/bin/env bash
# Shared by the Linux runtime probes and GUI and headless tests.
# The packaging checks supply root, app and failed. All callers run in a
# fresh directory and use the same style array prepared with the fixture.
prepare_sample() {
    printf 'S\tB8go\t*\tLN:i:800\tKC:i:10000\n' >node.gfa
    style=(--width 560 --nodelen 75000 --colour uniform --unicolpos '#cccccc' --outline 0 --fontsize 18)
}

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

# Qt also lists plugins it discovers but never loads. Require the load itself.
check_load() {
    if ! grep -F "\"$root/plugins/$2\" loaded library" "$1.err"; then
        echo "Did not see the packaged $2 load in $1"
        failed=1
    fi
}

# Use the same graph and options with each platform. The caller selects
# the environment and records failures in 'failed', including on stock images.
render_samples() {
    local platform=$1 ext
    for ext in png jpg svg; do
        QT_DEBUG_PLUGINS=1 check "plain-$ext" 0 image node.gfa "plain.$ext" "${style[@]}"
        QT_DEBUG_PLUGINS=1 check "labels-$ext" 0 image node.gfa "labels.$ext" "${style[@]}" --names --lengths --depth
        if [[ ! -s plain.$ext || ! -s labels.$ext ]]; then failed=1; fi
        check_load "plain-$ext" "platforms/libq$platform.so"
        check_load "labels-$ext" "platforms/libq$platform.so"
    done
    check_load plain-jpg imageformats/libqjpeg.so
    check_load labels-jpg imageformats/libqjpeg.so
    if ! grep -Eq '<path .*d="[^"]*C' labels.svg; then
        echo "No glyph curves in labels.svg"
        failed=1
    fi
}

# On this light, straight node only the letters have enclosed light regions.
# Flood the exterior black. Missing text and solid rectangles both leave zero.
check_glyphs() {
    local actual convert=convert
    if command -v magick >/dev/null; then convert=magick; fi
    actual=$("$convert" "$1" -colorspace Gray -threshold 50% -fill black \
        -draw 'color 0,0 floodfill' -alpha off -format '%[fx:mean*w*h>50]' info:)
    if [[ $actual != "$2" ]]; then
        echo "Glyph check failed for $1 (expected $2, got $actual)" >&2
        exit 1
    fi
}
