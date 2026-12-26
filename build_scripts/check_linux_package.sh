#!/usr/bin/env bash
# Run on a Linux Docker host. Only the disposable container installs packages.
set -euo pipefail
image=${1:?Usage: check_linux_package.sh image archive-directory results-directory}
archive=$(realpath "${2:?Missing archive directory}")
results=$(realpath -m "${3:?Missing results directory}")
tests=$(cd "$(dirname "$0")/../tests" && pwd)
mkdir -p "$results"
mkdir "$results"/{clean,headless-runtime,desktop-runtime,packages}
exec > >(tee "$results/check.log") 2>&1
work=$(mktemp -d)
container=
cleanup() {
    if [[ -n $container ]]; then docker rm -f "$container" >/dev/null || true; fi
    rm -rf "$work"
}
trap cleanup EXIT

# Verify exactly the file we unpack and keep its digest with each result.
cd "$archive"
tarballs=(*.tar.gz)
if [[ ${#tarballs[@]} != 1 || ! -f ${tarballs[0]} ||
      ! ${tarballs[0]} =~ ^Bandage-linux-x86_64-v([0-9]+\.[0-9]+\.[0-9]+)\.tar\.gz$ ]]; then
    echo "Expected one Bandage-linux-x86_64-vX.Y.Z.tar.gz in $archive" >&2
    exit 1
fi
version=${BASH_REMATCH[1]}
sha256sum "${tarballs[0]}" | diff -u SHA256SUMS -
cp SHA256SUMS "$results/"
cat SHA256SUMS
tar -xzf "${tarballs[0]}" -C "$work"
bundle="$work/Bandage-linux-x86_64"
cmp build-info.txt "$bundle/build-info.txt"
cp "$bundle/build-info.txt" "$results/"
# Mount only the unpacked bundle and fixtures. Exercise relocation and spaces.
root="/opt/Bandage test"
docker pull "$image"
docker image inspect --format '{{.Id}} {{.Architecture}} {{.RepoDigests}}' "$image"
container=$(docker run -d --rm -v "$bundle:$root:ro" -v "$tests:/tests:ro" \
    -v "$results:/results" -e HOME=/tmp -e DEBIAN_FRONTEND=noninteractive "$image" sleep infinity)
run=(docker exec --user "$(id -u):$(id -g)" -e LC_ALL=C.UTF-8)
probe() {
    "${run[@]}" -w "/results/$1" "$container" bash /tests/linux_bundle_probe.sh "$root" "$2" "$version"
}

if [[ $image == fedora:* ]]; then
    install=(docker exec "$container" dnf -y --setopt=install_weak_deps=False install)
    headless=(libglvnd-glx libglvnd-egl libxkbcommon dbus-libs glib2 fontconfig dejavu-sans-fonts)
    desktop=(libX11-xcb libxkbcommon-x11 xcb-util-cursor xcb-util-keysyms xcb-util-wm
             libwayland-client libwayland-cursor libwayland-egl)
    tools=(ImageMagick diffutils libgomp 'libbz2.so.1()(64bit)')
    xvfb=(xorg-x11-server-Xvfb xorg-x11-xauth)
    window_manager=fluxbox
elif [[ $image == archlinux:* ]]; then
    install=(docker exec "$container" pacman -S --needed --noconfirm)
    headless=(libglvnd libx11 libxkbcommon dbus glib2 fontconfig ttf-dejavu)
    desktop=(libxkbcommon-x11 xcb-util-cursor xcb-util-keysyms xcb-util-wm wayland)
    tools=(imagemagick libjpeg-turbo diffutils libgomp bzip2)
    xvfb=(xorg-server-xvfb xorg-xauth)
    window_manager=fluxbox
else
    install=(docker exec "$container" apt-get install -y --no-install-recommends)
    glib=libglib2.0-0t64
    if [[ $image == ubuntu:22.04 || $image == debian:12-* ]]; then glib=libglib2.0-0; fi
    headless=(libgl1 libegl1 libxkbcommon0 libdbus-1-3 "$glib" libfontconfig1 fonts-dejavu-core)
    desktop=(libx11-xcb1 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-keysyms1
             libxcb-randr0 libxcb-shape0 libxcb-sync1 libxcb-xfixes0
             libwayland-client0 libwayland-cursor0 libwayland-egl1)
    tools=(imagemagick ncbi-blast+)
    xvfb=(xvfb xauth)
    window_manager=openbox
fi

# Snapshot installed packages without adding any measurement tools. Count
# new names by architecture so upgrades affect size but aren't new packages.
inventory() {
    if [[ $image == fedora:* ]]; then
        docker exec "$container" rpm -qa --qf '%{NAME}:%{ARCH}\t%{VERSION}-%{RELEASE}\t%{SIZE}\n'
    elif [[ $image == archlinux:* ]]; then
        # pacman's local database stores exact byte counts, unlike pacman -Qi.
        docker exec "$container" bash -c 'cat /var/lib/pacman/local/*/desc' |
            awk '/^%NAME%$/ {getline; name=$0}
                 /^%VERSION%$/ {getline; version=$0}
                 /^%ARCH%$/ {getline; arch=$0}
                 /^%SIZE%$/ {getline; printf "%s:%s\t%s\t%s\n", name, arch, version, $0}'
    else
        # dpkg reports Installed-Size in KiB. Store bytes as for RPM.
        # shellcheck disable=SC2016
        docker exec "$container" dpkg-query -W \
            --showformat='${db:Status-Status}\t${Package}:${Architecture}\t${Version}\t${Installed-Size}\n' |
            awk '$1 == "installed" {printf "%s\t%s\t%.0f\n", $2, $3, $4 * 1024}'
    fi
}
previous=/dev/null
previous_kib=0
measure() {
    local stage=$1 current="$results/packages/$1.tsv" kib
    inventory | LC_ALL=C sort >"$current"
    test -s "$current"
    # /usr includes any manually copied BLAST+ binaries and
    # excludes repository indexes, package downloads and the mounted bundle.
    kib=$(docker exec "$container" du -skx /usr | awk '{print $1}')
    [[ $kib =~ ^[0-9]+$ ]] || { echo "Invalid du output: $kib" >&2; exit 1; }
    awk -v stage="$stage" -v delta="$((kib - previous_kib))" '
        FILENAME == ARGV[1] { old[$1] = 1; bytes -= $3; next }
        { if (!($1 in old)) added++; bytes += $3 }
        END { printf "| %s | %d | %.2f | %.2f |\n", stage, added, bytes/1048576, delta/1024 }
    ' "$previous" "$current" | tee -a "$results/usage.md"
    previous=$current
    previous_kib=$kib
}
cat >"$results/usage.md" <<EOF
### $image

Stock totals, then additions since the preceding stage.

| Stage | Packages | Installed size (MiB) | /usr disk usage (MiB) |
| --- | ---: | ---: | ---: |
EOF
echo '::group::Stock container (diagnostic)'
measure stock
clean=passed
probe clean full || clean='missing dependencies or failed checks (see clean logs)'
echo '::endgroup::'

echo '::group::Headless runtime and fonts'
case $image in
    archlinux:*) docker exec "$container" pacman -Syu --noconfirm ;;
    fedora:*) ;;
    *) docker exec "$container" apt-get update ;;
esac
echo "Headless packages: ${headless[*]}"
"${install[@]}" "${headless[@]}"
measure headless
headless_result=passed
probe headless-runtime headless || headless_result=failed
echo '::endgroup::'

echo '::group::Additional desktop libraries and full bundle audit'
echo "Desktop additions: ${desktop[*]}"
"${install[@]}" "${desktop[@]}"
measure desktop
desktop_result=passed
probe desktop-runtime full || desktop_result=failed
echo '::endgroup::'

# Test tools may themselves install missing libraries. Keep the runtime result
# even if all tests pass after adding ImageMagick and BLAST+.
echo '::group::Full headless regression suite'
"${install[@]}" "${tools[@]}"
if [[ $image == fedora:* || $image == archlinux:* ]]; then
    blast=ncbi-blast-2.16.0+-x64-linux.tar.gz
    digest=b0b13098c901d23b324ad1700e7471bb7408a7f7f517d74d5faad711be76e8f4
    curl -fsSL --retry 3 "https://ftp.ncbi.nlm.nih.gov/blast/executables/blast+/2.16.0/$blast" -o "$work/$blast"
    (cd "$work" && echo "$digest  $blast" | sha256sum -c -)
    tar -xzf "$work/$blast" -C "$work" ncbi-blast-2.16.0+/bin/{blastn,tblastn,makeblastdb}
    docker cp "$work/ncbi-blast-2.16.0+/bin/." "$container:/usr/local/bin/"
fi
measure tools
"${run[@]}" "$container" blastn -version
suite=passed
"${run[@]}" -e BANDAGE_TEST_ARTIFACTS=/results "$container" \
    bash /tests/bandage_headless_tests.sh "$root/Bandage" \
    /results/headless-runtime /results/desktop-runtime || suite=failed
echo '::endgroup::'

# Install the display servers last so they cannot supply missing dependencies
# or change fonts during the no-display checks.
echo '::group::Packaged GUI under Xvfb'
# Openbox crashed before Bandage started on Fedora 44 and Arch.
"${install[@]}" "${xvfb[@]}" "$window_manager" wmctrl
"${run[@]}" "$container" mkdir -m 700 /tmp/bandage-runtime
run+=(-e XDG_RUNTIME_DIR=/tmp/bandage-runtime)
mkdir "$results/xcb"
xcb=passed
# Fit the default 1465 x 924 window and its decorations in the screenshot.
"${run[@]}" -w /results/xcb "$container" xvfb-run -a -s '-screen 0 1600x1050x24' \
    bash /tests/linux_gui_tests.sh "$root" xcb "$window_manager" || xcb=failed
echo '::endgroup::'

summary=("- Stock image — $clean" "- Headless runtime — $headless_result"
         "- Desktop dependencies — $desktop_result" "- Headless tests — $suite"
         "- Xvfb — $xcb")
if [[ $image == ubuntu:24.04 ]]; then
    echo '::group::Full packaged CLI suite under Xvfb'
    cli=passed
    "${run[@]}" "$container" \
        timeout 300 xvfb-run -a bash /tests/bandage_command_line_tests.sh "$root/Bandage" \
        2>&1 | tee "$results/cli.log" || cli=failed
    echo '::endgroup::'

    echo '::group::Packaged GUI under headless Wayland'
    "${install[@]}" sway grim jq
    mkdir "$results/wayland"
    wayland=passed
    "${run[@]}" -w /results/wayland "$container" bash /tests/linux_gui_tests.sh "$root" wayland || wayland=failed
    echo '::endgroup::'
    summary+=("- CLI tests — $cli" "- Wayland — $wayland")
fi
cat "$results/usage.md" >>"${GITHUB_STEP_SUMMARY:-/dev/null}"
printf '%s\n' "" "${summary[@]}" | tee -a "${GITHUB_STEP_SUMMARY:-/dev/null}"
[[ $headless_result == passed && $desktop_result == passed && $suite == passed &&
   $xcb == passed && ${cli:-passed} == passed && ${wayland:-passed} == passed ]]
