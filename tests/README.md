# Running the Bandage tests

Build the app and Qt tests in separate directories. Use a Qt 6 desktop kit
with Widgets, SVG and Qt Test. The full tests also require NCBI BLAST+
(`makeblastdb`, `blastn`, `tblastn`), Bash and ImageMagick (`magick` or
`identify`). BLAST+ is optional for ordinary Bandage use.

From the repository root on macOS or Linux, set `QMAKE` to the kit's qmake
executable. For example, use `QMAKE="$HOME/Qt/6.12.1/macos/bin/qmake"` on
macOS or `QMAKE=qmake6` for Ubuntu's Qt packages.

```bash
for target in Bandage BandageTests; do
    mkdir -p "build/$target"
    (cd "build/$target" && "$QMAKE" "../../$target.pro" CONFIG+=release && make -j4) || break
done
```

Run the two suites separately so you see both results. These commands use
Qt's offscreen platform so they can run without opening windows.

```bash
# macOS
QT_QPA_PLATFORM=offscreen build/BandageTests/BandageTests.app/Contents/MacOS/BandageTests
QT_QPA_PLATFORM=offscreen bash tests/bandage_command_line_tests.sh build/Bandage/Bandage.app/Contents/MacOS/Bandage

# Linux
QT_QPA_PLATFORM=offscreen build/BandageTests/BandageTests
QT_QPA_PLATFORM=offscreen bash tests/bandage_command_line_tests.sh build/Bandage/Bandage
bash tests/bandage_headless_tests.sh build/Bandage/Bandage
```

The extra Linux script clears the display variables and `QT_QPA_PLATFORM` to
test automatic headless startup. Run it without Xvfb. It uses Qt's offscreen
and minimal plugins, a system font such as DejaVu Sans, GNU `timeout` and
ImageMagick (`magick` or `convert`). It checks actual glyph shapes, including
the failure case where Qt would otherwise render solid rectangles.

On Windows, see the [build and test workflow](../.github/workflows/build-and-test.yml)
and [MSVC build script](../build_scripts/bandage_build_windows.bat).
Run the CLI script with Git Bash and pass it the path to `Bandage.exe`.

Pass a test method name such as `loadFastg` to BandageTests to run just that
case. Keep the source fixtures in place. Both suites use temporary directories
for generated files. The CLI script exits 1 for failed checks and 2 for a
missing executable or ImageMagick.

If the viewport comparison in `nodeNameRendering` fails, download the
job's `nodeNameRendering-*` artifact. It contains the captures before and
after renaming the node. For equal-sized captures, `diff.png` highlights
changed pixels in magenta and `pixels.tsv` lists their zero-based coordinates
from the top left and both colours as `#AARRGGBB`. The test log includes
image metadata. To capture a local failure, set `BANDAGE_TEST_ARTIFACTS`
to a fresh directory under `build/` when running BandageTests.

To check CSV and TSV import, pass `splitCsv`, `loadCsvData`, `loadCsvDataTrinity`,
`loadCsvLabelsAndColours`, `csvColourCategories` and `csvImportFailure` to the
Qt test executable.

## Windows packaging

Run [Windows packaging](../.github/workflows/windows-packaging.yml) manually in
GitHub Actions. Select the revision to build. Wait for **both** jobs to pass.
The first builds Bandage and BandageTests with MSVC x64 and Qt 6.12.1, checks
the DLL dependencies and runs the Qt suite offscreen. The second tests the
ZIP on a fresh Windows runner without installing Qt.

Download the run's artifacts with `gh run download RUN_ID` in a fresh folder.

- In `windows-x86_64/`, run `shasum -a 256 -c SHA256SUMS` on the Mac. Check
  the revision and tool versions in `build-info.txt`. Keep the versioned ZIP
  intact for manual publication. It is available even if the second job fails.
- In `windows-checks/`, compare the plain and labelled PNG, JPEG and SVG
  exports. Look for B8go, 800 bp and 12.5x without boxes or clipping.
  Check the `loaded library` lines in `plain-jpg.log` and `labels-jpg.log`
  for the extracted minimal and Windows plugins respectively, and JPEG in
  both. `modules.txt` lists the DLLs loaded by the GUI.

The package checks use Bandage's default platform selection. Forcing
`QT_QPA_PLATFORM=offscreen` would bypass both platforms. The smoke test
opens a graph with `load node.gfa --draw --names`, checks the window title
and closes the window. Check the actual drawing on a Windows desktop.
The full CLI suite runs after the isolated checks, with BLAST+ on PATH.

## Linux packaging check

Run [Linux packaging check](../.github/workflows/linux-packaging-check.yml)
manually in GitHub Actions. Wait for **all seven jobs** to pass. The Ubuntu
24.04 runner downloads Qt 6.12.1. An Ubuntu 22.04 container mounts the kit
read-only, builds both targets, packages Bandage and runs BandageTests
offscreen with BLAST+. Check `linux-qt-tests/qt.log` and any
`nodeNameRendering/` captures. There is no automatic publication.

Ubuntu 22.04 and 24.04, Debian 12 and 13 slim, Fedora 44 and Arch Linux
each get a fresh job without the Qt kit. Each job checks the same archive's
SHA-256 and embedded build details, mounts the extraction read-only at
`/opt/Bandage test` and checks the launcher's version against the filename.

Download the artifacts within 14 days with `gh run download RUN_ID` in a
fresh directory. In `linux-x86_64/`, run `shasum -a 256 -c SHA256SUMS`
on the Mac. Keep `Bandage-linux-x86_64-vX.Y.Z.tar.gz` intact. Its version
comes from `Bandage.pro`. Check `build-info.txt` for the revision, runner,
container digest, tool versions and highest required GLIBC, GLIBCXX and
CXXABI versions per binary. A dash means no numeric requirement for that family.

Compare each `packaging-check-*/SHA256SUMS` with the original and review
`check.log` and the saved files, including on failed jobs.

- `clean/` records the stock container before any installs. Failures here
  are diagnostic. Look for missing libraries in `dependencies.log`.
- `headless-runtime/` tests just the common libraries and system font.
  Its `dependencies.log` covers Bandage, offscreen, JPEG and their indirect
  dependencies.
- `desktop-runtime/` repeats the tests after adding desktop libraries.
  It checks every bundled object, including XCB and Wayland, without a
  display server. Check `minimal.err` for the bundled minimal plugin load
  during an explicit `--help` test.
- `headless/` contains the full no-display suite's working files after
  installing ImageMagick and BLAST+. The suite also checks glyphs in the
  PNGs and JPEGs saved by both earlier runtime probes.
- `xcb/` records two launches under Xvfb with default platform selection.
  If startup fails, check `fluxbox.log` on Fedora and Arch or `openbox.log`
  on Ubuntu and Debian. Check `startup.err` and `graph.err` for the bundled
  `platforms/libqxcb.so` load. The tests look for `Bandage` and then
  `Bandage - node.gfa` from `load node.gfa --draw --names` in separate
  sessions. Both must exit normally after a window close request.
- On Ubuntu 24.04, `cli.log` records the full CLI suite under Xvfb. Some
  invalid arguments initialise the GUI. `wayland/` repeats the GUI checks
  under headless Sway with Xwayland disabled. Check the native window in
  `graph.json` and the bundled `platforms/libqwayland.so` load in `graph.err`.

Every stage after the stock probe must pass. In each runtime directory,
check `dependencies.log` for missing libraries or symbol versions and confirm
Qt and ICU resolve inside the bundle. Check the `loaded library` lines in
`plain-jpg.err` and `labels-jpg.err` for the extracted offscreen and JPEG
plugins. Inspect plain and labelled PNG, JPEG and SVG for B8go, 800 bp and
12.5x without rectangles or clipping. Compare with the same files in
`xcb/` and `wayland/`. Only these reference exports set `QT_QPA_PLATFORM`
to the desktop backend. The checker reports byte differences in `check.log`
and requires valid glyphs on each backend. Review `graph.png` where available
and check drawing and desktop integration by hand on actual displays.

The job summary and `usage.md` show stock totals and each subsequent
install's additional packages and disk use. Add the headless and desktop
rows for the full runtime. Each `packages/*.tsv` lists installed packages
by name and architecture, version and installed bytes. Upgrades affect the
size difference without counting as new packages. The separate `du` column
measures blocks under `/usr`, including the manually copied BLAST+
executables on Fedora and Arch. Arch's headless step includes a system
upgrade. Measurements finish before installing GUI test tools and exclude
the mounted bundle and package caches in `/var`.

To repeat a check on a Linux Docker host, run as a non-root user with
Docker access. Pass the downloaded directory containing the tarball,
`SHA256SUMS` and `build-info.txt`, and a new results directory.

```bash
bash build_scripts/check_linux_package.sh ubuntu:24.04 linux-x86_64 results
```
