#!/usr/bin/env bash
# Run on a Linux Docker host. Only the disposable container installs packages.
set -euo pipefail
image=${1:?Usage: check_linux_package.sh image archive-directory results-directory}
archive=$(realpath "${2:?Missing archive directory}")
results=$(realpath -m "${3:?Missing results directory}")
tests=$(cd "$(dirname "$0")/../tests" && pwd)
mkdir -p "$results"
mkdir "$results/clean" "$results/runtime"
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
tarballs=(Bandage-linux-x86_64-experimental-*.tar.gz)
if [[ ${#tarballs[@]} != 1 || ! -f ${tarballs[0]} ]]; then
    echo "Expected one experimental Bandage archive in $archive" >&2
    exit 1
fi
sha256sum "${tarballs[0]}" | diff -u SHA256SUMS -
cp SHA256SUMS "$results/"
cat SHA256SUMS
tar -xzf "${tarballs[0]}" -C "$work"
bundle="$work/Bandage-linux-x86_64"
cp "$bundle/build-info.txt" "$results/"
# Mount only the unpacked bundle and fixtures. Exercise relocation and spaces.
root="/opt/Bandage test"
docker pull "$image"
docker image inspect --format '{{.Id}} {{.Architecture}} {{.RepoDigests}}' "$image"
container=$(docker run -d --rm -v "$bundle:$root:ro" -v "$tests:/tests:ro" \
    -v "$results:/results" -e HOME=/tmp -e DEBIAN_FRONTEND=noninteractive "$image" sleep infinity)
run=(docker exec --user "$(id -u):$(id -g)")
probe() {
    "${run[@]}" -w "/results/$1" "$container" bash /tests/linux_bundle_probe.sh "$root"
}

echo '::group::Stock container (diagnostic)'
clean=passed
probe clean || clean='missing dependencies or failed checks (see clean logs)'
echo '::endgroup::'

echo '::group::Runtime libraries and fonts'
if [[ $image == fedora:* ]]; then
    install=(docker exec "$container" dnf -y --setopt=install_weak_deps=False install)
    "${install[@]}" libglvnd-glx libglvnd-egl libglvnd-opengl fontconfig freetype \
        dejavu-sans-fonts dbus-libs glib2 libX11-xcb libXext libXrender libSM \
        libxkbcommon-x11 xcb-util-cursor xcb-util-image xcb-util-keysyms \
        xcb-util-renderutil xcb-util-wm libwayland-client libwayland-cursor libwayland-egl
else
    docker exec "$container" apt-get update
    install=(docker exec "$container" apt-get install -y --no-install-recommends)
    glib=libglib2.0-0t64
    if [[ $image == ubuntu:22.04 || $image == debian:12-* ]]; then glib=libglib2.0-0; fi
    "${install[@]}" libgl1 libegl1 libopengl0 libfontconfig1 libfreetype6 \
        fonts-dejavu-core libdbus-1-3 "$glib" libx11-xcb1 libxext6 libxrender1 libsm6 \
        libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
        libxcb-randr0 libxcb-render-util0 libxcb-shape0 libxcb-sync1 libxcb-xfixes0 \
        libwayland-client0 libwayland-cursor0 libwayland-egl1
fi
runtime=passed
probe runtime || runtime=failed
echo '::endgroup::'

# Test tools may themselves install missing libraries. Keep the runtime result
# even if all tests pass after adding ImageMagick and BLAST+.
echo '::group::Full headless regression suite'
if [[ $image == fedora:* ]]; then
    "${install[@]}" ImageMagick diffutils libgomp 'libbz2.so.1()(64bit)'
    blast=ncbi-blast-2.16.0+-x64-linux.tar.gz
    digest=b0b13098c901d23b324ad1700e7471bb7408a7f7f517d74d5faad711be76e8f4
    curl -fsSL --retry 3 "https://ftp.ncbi.nlm.nih.gov/blast/executables/blast+/2.16.0/$blast" -o "$work/$blast"
    (cd "$work" && echo "$digest  $blast" | sha256sum -c -)
    tar -xzf "$work/$blast" -C "$work" ncbi-blast-2.16.0+/bin/{blastn,tblastn,makeblastdb}
    docker cp "$work/ncbi-blast-2.16.0+/bin/." "$container:/usr/local/bin/"
else
    "${install[@]}" imagemagick ncbi-blast+
fi
"${run[@]}" "$container" blastn -version
suite=passed
"${run[@]}" -e BANDAGE_TEST_ARTIFACTS=/results "$container" \
    bash /tests/bandage_headless_tests.sh "$root/Bandage" || suite=failed
echo '::endgroup::'
printf '%s\n' "### $image" "- Stock image — $clean" "- Runtime dependencies — $runtime" \
    "- Headless tests — $suite" | tee -a "${GITHUB_STEP_SUMMARY:-/dev/null}"
[[ $runtime == passed && $suite == passed ]]
