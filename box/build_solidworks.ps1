# Compiles BuildP4Box.cs against the SOLIDWORKS interop and runs it.
# Run:  powershell -ExecutionPolicy Bypass -File build_solidworks.ps1
$ErrorActionPreference = 'Stop'
$here    = $PSScriptRoot
$interop = 'D:\Solidworks Toolbox\SOLIDWORKS\api\redist\SolidWorks.Interop.sldworks.dll'
$csc     = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$bin     = Join-Path $env:TEMP 'BuildP4Box'
New-Item -ItemType Directory -Force $bin | Out-Null
Copy-Item $interop $bin -Force
& $csc /nologo /platform:x64 /out:"$bin\BuildP4Box.exe" /reference:"$bin\SolidWorks.Interop.sldworks.dll" "$here\BuildP4Box.cs"
if ($LASTEXITCODE -ne 0) { throw 'compile failed' }
& "$bin\BuildP4Box.exe" (Join-Path $here 'SolidWorks')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
# the four parts that fit a 256 x 256 x 256 mm printer
$print = Join-Path $here 'PRINT_256'
New-Item -ItemType Directory -Force $print | Out-Null
$i = 0
foreach ($part in 'p4_shell_left', 'p4_shell_right', 'p4_bezel_left', 'p4_bezel_right') {
    $i++
    Copy-Item (Join-Path $here "SolidWorks\$part.STL") (Join-Path $print "${i}_$part.stl") -Force
}
exit 0
