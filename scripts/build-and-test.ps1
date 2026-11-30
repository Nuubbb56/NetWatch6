[CmdletBinding()]
param(
    [ValidateSet('dev', 'release')]
    [string]$Preset = 'dev'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Push-Location $projectRoot
try {
    cmake --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw "CMake-Konfiguration fehlgeschlagen." }

    cmake --build --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw "C++-Build fehlgeschlagen." }

    ctest --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw "Automatisierte Tests fehlgeschlagen." }
} finally {
    Pop-Location
}

