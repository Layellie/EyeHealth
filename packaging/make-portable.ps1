param(
    [string]$QtDir = "C:\Qt\6.8.3\mingw_64",
    [string]$MinGW = "C:\Qt\Tools\mingw1310_64\bin",
    [string]$CMake = "$env:LOCALAPPDATA\Programs\CLion\bin\cmake\win\x64\bin\cmake.exe",
    [string]$Ninja = "$env:LOCALAPPDATA\Programs\CLion\bin\ninja\win\x64\ninja.exe"
)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root "build-release"
$env:PATH = "$MinGW;$QtDir\bin;$env:PATH"

& $CMake -S $root -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release `
    "-DCMAKE_PREFIX_PATH=$QtDir" "-DCMAKE_MAKE_PROGRAM=$Ninja" `
    "-DCMAKE_CXX_COMPILER=$MinGW\g++.exe"
if ($LASTEXITCODE -ne 0) { throw "configure failed" }
& $CMake --build $build
if ($LASTEXITCODE -ne 0) { throw "build failed" }

$dist = Join-Path $root "dist\EyeHealth-portable"
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item (Join-Path $build "EyeHealth.exe") $dist

& "$QtDir\bin\windeployqt.exe" --release --qmldir (Join-Path $root "qml") `
    --no-opengl-sw --no-system-d3d-compiler --no-svg --no-translations `
    --exclude-plugins qjpeg,qgif,qtiff,qwbmp,qwebp,qico,qtuiotouchplugin,qnetworklistmanager,qschannelbackend,qcertonlybackend `
    (Join-Path $dist "EyeHealth.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

# Remove QML debug/profiler plugins and developer type metadata not needed at runtime.
$qmlTooling = Join-Path $dist "qmltooling"
if (Test-Path $qmlTooling) { Remove-Item $qmlTooling -Recurse -Force }
Get-ChildItem $dist -Recurse -Filter "*.qmltypes" -File | Remove-Item -Force

# marker file switches the app to portable mode (settings in EyeHealth.ini next to the exe)
New-Item -ItemType File -Force (Join-Path $dist "portable") | Out-Null
Compress-Archive -Path "$dist\*" -DestinationPath (Join-Path $root "dist\EyeHealth-portable.zip") -Force
Write-Host "portable zip ready: dist\EyeHealth-portable.zip"

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (Test-Path $iscc) {
    & $iscc (Join-Path $PSScriptRoot "installer.iss")
    Write-Host "installer ready: dist\EyeHealth-Setup-1.1.0.exe"
} else {
    Write-Host "Inno Setup not found - skipped installer (install from jrsoftware.org and rerun)."
}
