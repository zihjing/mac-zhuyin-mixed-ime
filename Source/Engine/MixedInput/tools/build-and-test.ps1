# Builds the mixed-input library, tool and tests on Windows with MinGW, then
# runs the tests.
#
# The toolchain (g++, cmake, ninja) comes from a conda environment made with:
#   conda create -n ime-build --override-channels -c conda-forge git gxx cmake ninja
#
# Usage:
#   powershell -File tools\build-and-test.ps1 [-ToolchainRoot <conda env dir>] [-NoTest]

param(
    [string]$ToolchainRoot = "$env:USERPROFILE\anaconda3\envs\ime-build",
    [switch]$NoTest
)

$ErrorActionPreference = 'Stop'

$bin = Join-Path $ToolchainRoot 'Library\bin'
if (-not (Test-Path (Join-Path $bin 'g++.exe'))) {
    Write-Error "g++.exe not found under $bin. Pass -ToolchainRoot."
}

$env:PATH = "$bin;$(Join-Path $ToolchainRoot 'Library\mingw-w64\bin');$(Join-Path $ToolchainRoot 'Library\usr\bin');$env:PATH"

$source = Split-Path -Parent $PSScriptRoot
$build = Join-Path $source 'build'
$binForward = $bin -replace '\\', '/'
$enableTest = if ($NoTest) { 'Off' } else { 'On' }

# conda-forge's MinGW does not put a plain ar.exe on the PATH, so CMake has to
# be told where the prefixed ones are.
& cmake -S $source -B $build -G Ninja `
    "-DCMAKE_BUILD_TYPE=Release" `
    "-DENABLE_TEST=$enableTest" `
    "-DCMAKE_AR=$binForward/x86_64-w64-mingw32-ar.exe" `
    "-DCMAKE_RANLIB=$binForward/x86_64-w64-mingw32-ranlib.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& cmake --build $build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if (-not $NoTest) {
    & ctest --test-dir $build --output-on-failure
    exit $LASTEXITCODE
}
