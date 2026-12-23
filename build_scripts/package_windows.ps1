# Run by bandage_build_windows.bat from the checkout root. Never reuse a stage.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = (New-Item -ItemType Directory build/stage/Bandage).FullName
$dist = (New-Item -ItemType Directory build/dist).FullName
$qt = qmake -query QT_INSTALL_PREFIX
$qtVersion = qmake -query QT_VERSION
if ((Get-Content Bandage.pro -Raw) -notmatch '(?m)^VERSION\s*=\s*(\d+\.\d+\.\d+)\s*$') {
    throw 'Cannot read VERSION from Bandage.pro'
}
$version = $Matches[1]
$archive = "Bandage-Windows-x86_64-v$version.zip"

Copy-Item build/Bandage/release/Bandage.exe $root
# By default windeployqt selects only qwindows. Plain images need qminimal (#126).
windeployqt --release --no-translations --no-compiler-runtime --no-opengl-sw `
    --include-plugins qminimal "$root/Bandage.exe"
"[Paths]`nPrefix=.`nPlugins=." | Set-Content "$root/qt.conf"

# Use the toolchain's redistributable DLLs alongside the app, without an installer.
$crt = Join-Path $env:VCToolsRedistDir 'x64/Microsoft.VC143.CRT'
Copy-Item "$crt/*.dll" $root
Copy-Item COPYING $root
foreach ($module in 'qtbase', 'qtsvg') {
    $notice = "$qt/sbom/$module-$qtVersion.spdx"
    if (Test-Path $notice) { Copy-Item $notice $root }
}

# Audit plugins too. A system-wide Visual C++ installation can hide missing DLLs.
$info = "$dist/build-info.txt"
@(
    "Bandage $version x86-64 ($env:GITHUB_SHA)"
    "Runner $env:ImageOS $env:ImageVersion"
    "Qt $qtVersion, MSVC $env:VCToolsVersion, Windows SDK $env:WindowsSDKVersion"
    "CRT $crt"
) | Tee-Object -FilePath $info
foreach ($file in Get-ChildItem $root -Recurse -File -Include *.exe,*.dll) {
    $dump = dumpbin /nologo /headers /dependents $file.FullName
    if (!($dump -match '^\s*8664 machine ')) { throw "Expected x64 binary: $file" }
    $imports = $dump -match '^\s+\S+\.dll\s*$' | ForEach-Object { $_.Trim() }
    if ($file.Name -eq 'Bandage.exe' -and $imports -notcontains 'Qt6Core.dll') {
        throw 'Could not identify Bandage imports with dumpbin'
    }
    "$($file.Name) -> $($imports -join ', ')" | Add-Content $info
    foreach ($dll in $imports) {
        if (Test-Path "$root/$dll") { continue }
        if ($dll -match '^(Qt6|msvcp14|vcruntime14|concrt14)' -or
            ($dll -notmatch '^(api|ext)-ms-' -and !(Test-Path "$env:SystemRoot/System32/$dll"))) {
            throw "$($file.Name) needs missing $dll"
        }
    }
}

Compress-Archive -Path $root -DestinationPath "$dist/$archive"
$hash = (Get-FileHash "$dist/$archive" -Algorithm SHA256).Hash.ToLowerInvariant()
# macOS shasum treats a trailing carriage return as part of the file name.
"$hash  $archive`n" | Set-Content -NoNewline "$dist/SHA256SUMS"
Get-Content "$dist/SHA256SUMS"
