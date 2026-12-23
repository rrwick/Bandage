@echo off
setlocal
rem Run from the checkout root with the Qt MSVC x64 kit on PATH.
call "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
qmake -v || exit /b 1
for %%T in (Bandage BandageTests) do (
    if not exist build\%%T mkdir build\%%T || exit /b 1
    pushd build\%%T || exit /b 1
    qmake ..\..\%%T.pro CONFIG+=release || exit /b 1
    nmake /NOLOGO release || exit /b 1
    popd
)

rem Package in the same developer environment for dumpbin and the x64 CRT.
if /i "%~1"=="package" pwsh -NoProfile -File build_scripts\package_windows.ps1
exit /b %errorlevel%
