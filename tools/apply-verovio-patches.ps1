# Thin Windows convenience wrapper. The real implementation is the
# cross-platform CMake script apply-verovio-patches.cmake (works on
# Windows / macOS / Linux without git, patch, python or PowerShell):
#
#   cmake -DVEROVIO_ROOT=<dir> [-DREVERSE=ON] -P apply-verovio-patches.cmake
#
# mxl2jpg's CMake configure also applies the patches automatically.
param(
    [string]$VerovioRoot = (Join-Path (Split-Path -Parent $PSScriptRoot) "..\verovio-version-6.5.0"),
    [switch]$Reverse
)
$cmakeScript = Join-Path $PSScriptRoot "apply-verovio-patches.cmake"
$patchDir = Join-Path (Split-Path -Parent $PSScriptRoot) "patches"
$cargs = @("-DVEROVIO_ROOT=$VerovioRoot", "-DPATCH_DIR=$patchDir")
if ($Reverse) { $cargs += "-DREVERSE=ON" }
$cargs += @("-P", $cmakeScript)
& cmake @cargs
exit $LASTEXITCODE
