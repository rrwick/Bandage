#!/usr/bin/env bash
# Run in a fresh results directory in the test container, under xvfb-run
# for X11 or with a private headless compositor for native Wayland.
set -euo pipefail
root=$(realpath "${1:?Pass the unpacked Bandage directory}")
platform=${2:?Pass xcb or wayland}
app=$root/Bandage
source "$(dirname "$0")/linux_rendering.sh"
unset QT_QPA_PLATFORM QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH LD_LIBRARY_PATH
unset WAYLAND_DISPLAY WAYLAND_SOCKET XDG_SESSION_TYPE
ulimit -c 0
failed=0
prepare_sample

case $platform in
    xcb)
        window_manager=${3:?Pass the X11 window manager}
        "$window_manager" >"$window_manager.log" 2>&1 &
        wm=$!
        ;;
    wayland)
        unset DISPLAY
        echo 'xwayland disable' >sway.conf
        WLR_BACKENDS=headless WLR_RENDERER=pixman sway -c "$PWD/sway.conf" >sway.log 2>&1 &
        wm=$!
        ;;
    *) echo "Unknown platform: $platform" >&2; exit 2 ;;
esac
trap 'kill "$wm" 2>/dev/null || true' EXIT

ready() {
    if [[ $platform == xcb ]]; then
        wmctrl -m 2>/dev/null
    else
        local socket
        for socket in "$XDG_RUNTIME_DIR"/wayland-*; do
            if [[ -S $socket ]]; then
                export WAYLAND_DISPLAY=${socket##*/} XDG_SESSION_TYPE=wayland
                export SWAYSOCK="$XDG_RUNTIME_DIR/sway-ipc.$UID.$wm.sock"
                swaymsg -t get_version
                return
            fi
        done
        return 1
    fi
}

# The graph filename appears only after Bandage has parsed the graph.
window_id() {
    if [[ $platform == xcb ]]; then
        wmctrl -l | tee "$1.windows" | awk -v title="$2" '
            {id=$1; sub(/^[^ ]+ +[^ ]+ +[^ ]+ +/, ""); if ($0 == title) print id}'
    else
        swaymsg -r -t get_tree | tee "$1.json" |
            jq -r --arg title "$2" '.. | objects | select(.name == $title and .shell == "xdg_shell") | .id'
    fi
}

launch() {
    local name=$1 title=$2 pid id= i
    shift 2
    QT_DEBUG_PLUGINS=1 timeout -k 5 30 "$app" "$@" >"$name.out" 2>"$name.err" &
    pid=$!
    for ((i=0; i<150; i++)); do
        kill -0 "$pid" 2>/dev/null || break
        # A newly started window manager may not have a client list yet.
        id=$(window_id "$name" "$title") || id=
        [[ -z $id ]] || break
        sleep 0.1
    done
    if [[ -z $id ]]; then
        echo "Did not see '$title' on $platform" >&2
        tail -n 20 "$name.err" >&2
        exit 1
    fi
    echo "Found '$title' ($id) on $platform"
    # Give the layout worker a chance to finish before capturing the screen.
    sleep 1
    if [[ $platform == xcb ]]; then
        if command -v import >/dev/null; then import -silent -window root "$name.png"; fi
        wmctrl -i -c "$id"
    else
        grim "$name.png"
        swaymsg "[con_id=$id] kill"
    fi
    wait "$pid" || { echo "$name did not exit cleanly (status $?)" >&2; exit 1; }
    check_load "$name" "platforms/libq$platform.so"
}

for ((i=0; i<100; i++)); do
    if ready; then break; fi
    if ! kill -0 "$wm" 2>/dev/null; then
        cat ./*.log >&2
        exit 1
    fi
    sleep 0.1
done
[[ $i -lt 100 ]] || { echo "Timed out starting $platform" >&2; exit 1; }
launch startup Bandage
launch graph 'Bandage - node.gfa' load node.gfa --draw --names

# Bandage normally selects offscreen even with a display. Override it only
# for the desktop reference exports. Font metrics can vary across platforms.
QT_QPA_PLATFORM=$platform render_samples "$platform"
for ext in png jpg; do
    check_glyphs "plain.$ext" 0
    check_glyphs "labels.$ext" 1
done
for file in {plain,labels}.{png,jpg,svg}; do
    if cmp -s "$file" "../desktop-runtime/$file"; then
        echo "$file identical to offscreen"
    else
        echo "$file differs from offscreen, inspect visually"
    fi
done
exit "$failed"
