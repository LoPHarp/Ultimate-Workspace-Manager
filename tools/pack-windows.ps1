# tools/pack-windows.ps1 <build folder> <output folder>
# Puts the program and everything it needs into one folder. Run it in the "x64 Native Tools" prompt with Qt in PATH.
param([string]$Build = "build", [string]$Out = "out\WorkspaceManager")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot
New-Item -ItemType Directory -Force $Out | Out-Null
# Qt puts programs into the top of the build folder on Windows.
$exe = "$Build\uwm.exe", "$Build\src\uwm.exe" | Where-Object { Test-Path $_ } | Select-Object -First 1
Copy-Item $exe "$Out\WorkspaceManager.exe"
Copy-Item -Recurse -Force "$root\scripts" "$Out\scripts"
windeployqt --release --no-translations --no-compiler-runtime --no-opengl-sw --qmldir "$root\src\qml" "$Out\WorkspaceManager.exe"
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
# The runtime of Visual C++ lies next to the program, so nothing has to be installed.
$crt = Get-ChildItem "$env:VCToolsRedistDir\x64" -Directory -Filter "Microsoft.VC*.CRT" | Select-Object -First 1
Copy-Item "$($crt.FullName)\*.dll" $Out
