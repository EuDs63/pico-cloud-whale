$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$null=New-Item -ItemType Directory -Force "$root/build"
& g++.exe -std=c++17 -O2 -Wall -Wextra "$PSScriptRoot/sim.cpp" "$root/src/pilot.cpp" -o "$root/build/sim.exe"
if ($LASTEXITCODE) {throw "Failed to compile test"}
& "$root/build/sim.exe"
if ($LASTEXITCODE) {throw "Flight test failed"}
