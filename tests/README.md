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
for the MSVC build commands. Run the CLI script with Git Bash and pass it the
path to `Bandage.exe`.

Pass a test method name such as `loadFastg` to BandageTests to run just that
case. Keep the source fixtures in place. Both suites use temporary directories
for generated files. The CLI script exits 1 for failed checks and 2 for a
missing executable or ImageMagick.

To check CSV and TSV import, pass `splitCsv`, `loadCsvData`, `loadCsvDataTrinity`,
`loadCsvLabelsAndColours`, `csvColourCategories` and `csvImportFailure` to the
Qt test executable.
