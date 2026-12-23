# Run on a fresh runner from the checkout root, before installing test tools.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$results = (New-Item -ItemType Directory build/results).FullName
$zip = Get-Item build/dist/Bandage-Windows-x86_64-v*.zip
if ($zip.Count -ne 1) { throw 'Expected one Windows ZIP' }
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash
if ((Get-Content build/dist/SHA256SUMS) -ne "$hash  $($zip.Name)") { throw 'ZIP checksum mismatch' }
Expand-Archive -LiteralPath $zip -DestinationPath 'build/Unpacked ZIP'
$root = (Resolve-Path 'build/Unpacked ZIP/Bandage').Path
$app = "$root/Bandage.exe"
foreach ($file in 'Bandage.exe', 'qt.conf', 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll',
         'Qt6Svg.dll', 'platforms/qwindows.dll', 'platforms/qminimal.dll',
         'imageformats/qjpeg.dll', 'msvcp140.dll', 'vcruntime140.dll') {
    if (!(Test-Path "$root/$file" -PathType Leaf)) { throw "Missing $file in ZIP" }
}

# Keep the working directory, DLL search path and Qt settings independent of the kit.
Set-Location $results
$originalPath = $env:PATH
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Remove-Item Env:QT_*, Env:QTDIR -ErrorAction SilentlyContinue
$env:QT_FORCE_STDERR_LOGGING = '1'
$env:QT_DEBUG_PLUGINS = '1'
"S`tB8go`t*`tLN:i:800`tKC:i:10000" | Set-Content node.gfa

function Invoke-Bandage($name, [string[]]$arguments) {
    Write-Host "Bandage $arguments"
    $process = Start-Process $app -ArgumentList $arguments -PassThru -RedirectStandardOutput "$name.out" `
        -RedirectStandardError "$name.log"
    if (!$process.WaitForExit(30000)) {
        $process.Kill()
        throw "Timeout running $name"
    }
    if ($process.ExitCode -ne 0) {
        Get-Content "$name.log"
        throw "$name exited with $($process.ExitCode)"
    }
}

function Assert-PluginLoaded($name, $plugin) {
    # Discovery alone also lists plugins that failed to load.
    $path = "$root/$plugin".Replace('\', '/')
    if (!(Select-String -Path "$name.log" -SimpleMatch -Pattern "`"$path`" loaded library")) {
        throw "Did not see $path load in $name.log"
    }
    Write-Host "$name loaded $path"
}

Invoke-Bandage version --version
$version = (Get-Content version.out) -replace '^Version: ', ''
if ("Bandage-Windows-x86_64-v$version.zip" -ne $zip.Name) {
    throw 'Bandage version does not match ZIP name'
}
Invoke-Bandage help --help
if (!(Select-String -Path help.out -SimpleMatch 'Usage:    Bandage')) { throw 'Missing help text' }
Assert-PluginLoaded help platforms/qminimal.dll
Invoke-Bandage info @('info', 'node.gfa', '--tsv')
if (!(Select-String -Path info.out -SimpleMatch "node.gfa`t1`t0`t0`t0`t800`t")) { throw 'Unexpected graph statistics' }

# Same light, straight node and glyph test as bandage_headless_tests.sh.
$style = @('--width', '560', '--nodelen', '75000', '--colour', 'uniform', '--unicolpos', '#cccccc',
           '--outline', '0', '--fontsize', '18')
foreach ($ext in 'png', 'jpg', 'svg') {
    Invoke-Bandage "plain-$ext" (@('image', 'node.gfa', "plain.$ext") + $style)
    Assert-PluginLoaded "plain-$ext" platforms/qminimal.dll
    Invoke-Bandage "labels-$ext" (@('image', 'node.gfa', "labels.$ext") + $style + @('--names', '--lengths', '--depth'))
    Assert-PluginLoaded "labels-$ext" platforms/qwindows.dll
}
Assert-PluginLoaded plain-jpg imageformats/qjpeg.dll
Assert-PluginLoaded labels-jpg imageformats/qjpeg.dll

# The main window adds the file name to its title only after loading the graph.
$gui = Start-Process $app -ArgumentList 'load node.gfa --draw --names' -PassThru -RedirectStandardError gui.log
try {
    $deadline = (Get-Date).AddSeconds(30)
    while (!$gui.HasExited -and $gui.MainWindowTitle -notlike 'Bandage - *node.gfa') {
        if ((Get-Date) -gt $deadline) { throw "Unexpected window: $($gui.MainWindowTitle)" }
        Start-Sleep -Milliseconds 250
        $gui.Refresh()
    }
    if ($gui.HasExited) { throw 'GUI quit before loading the graph' }
    Write-Host $gui.MainWindowTitle
    $gui.Modules.FileName | Set-Content modules.txt
    foreach ($module in $gui.Modules) {
        if ($module.ModuleName -match '^(Qt6|msvcp14|vcruntime14)' -and (Split-Path $module.FileName) -ne $root) {
            throw "Loaded outside ZIP: $($module.FileName)"
        }
    }
    # The modal layout progress dialog can briefly disable the main window.
    while (!$gui.CloseMainWindow()) {
        if ($gui.HasExited -or (Get-Date) -gt $deadline) { throw 'Could not close the main window' }
        Start-Sleep -Milliseconds 250
        $gui.Refresh()
    }
    if (!$gui.WaitForExit(15000) -or $gui.ExitCode -ne 0) {
        throw 'GUI did not close cleanly'
    }
} finally {
    if (!$gui.HasExited) { $gui.Kill() }
}
Assert-PluginLoaded gui platforms/qwindows.dll

# Restore access to ImageMagick only after all isolated launches.
$env:PATH = $originalPath
foreach ($ext in 'png', 'jpg') {
    foreach ($kind in 'plain', 'labels') {
        $image = "$kind.$ext"
        $graph = magick $image -colorspace Gray -format '%[fx:w==560&&minima<0.9&&maxima>0.95]' info:
        if ($graph -ne '1') { throw "Blank or wrong-sized export: $image" }
        # Flood the exterior black. Only real letters enclose light pixels.
        $glyphs = magick $image -colorspace Gray -threshold 50% -fill black `
            -draw 'color 0,0 floodfill' -alpha off -format '%[fx:mean*w*h>50]' info:
        if ($glyphs -ne [int]($kind -eq 'labels')) { throw "Unexpected glyphs in $image" }
    }
}
if (!(Select-String -Path plain.svg -Pattern '<path ') -or
    (Select-String -Path plain.svg -Pattern '<path .*d="[^"]*C') -or
    !(Select-String -Path labels.svg -Pattern '<path .*d="[^"]*C')) {
    throw 'Expected curved glyph outlines only in labelled SVG'
}
