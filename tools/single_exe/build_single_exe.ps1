param(
    [string]$QtBin = "C:\Qt\6.12.1\mingw_64\bin",
    [string]$MinGwBin = "C:\Qt\Tools\mingw1510_64\bin",
    [string]$CMakeBin = "C:\Qt\Tools\CMake_64\bin",
    [string]$NinjaBin = "C:\Qt\Tools\Ninja"
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Push-Location $RepoRoot
try {
    $env:PATH = "$QtBin;$MinGwBin;$CMakeBin;$NinjaBin;" + $env:PATH

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH="$($QtBin -replace '\\bin$','')" `
        -DCMAKE_CXX_COMPILER="$MinGwBin\g++.exe" `
        -DCMAKE_MAKE_PROGRAM="$NinjaBin\ninja.exe"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    cmake --build build
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Remove-Item -Recurse -Force build\stage -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path build\stage | Out-Null
    Copy-Item build\incident_room.exe build\stage\incident_room.exe
    Copy-Item -Recurse build\challenges build\stage\challenges

    & "$QtBin\windeployqt.exe" --release --no-translations --no-opengl-sw --no-system-d3d-compiler build\stage\incident_room.exe
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    foreach ($dll in @("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll")) {
        if (-not (Test-Path "build\stage\$dll") -and (Test-Path "$MinGwBin\$dll")) {
            Copy-Item "$MinGwBin\$dll" "build\stage\$dll"
        }
    }

    python tools\single_exe\pack.py build\stage build\single_exe\payload.bin
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & "$MinGwBin\windres.exe" tools\single_exe\launcher.rc -O coff -o build\single_exe\launcher_res.o
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & "$MinGwBin\g++.exe" -O2 -std=c++17 -Wall -Wextra -municode -mwindows `
        -static -static-libgcc -static-libstdc++ `
        tools\single_exe\launcher.cpp build\single_exe\launcher_res.o `
        -o IncidentRoom.exe -lz -lole32 -lshell32
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host "Built standalone single-file executable: $RepoRoot\IncidentRoom.exe"
} finally {
    Pop-Location
}
