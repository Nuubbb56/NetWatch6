[CmdletBinding()]
param(
    [string]$BuildRoot = 'build/dev'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$candidates = @(
    (Join-Path $projectRoot "$BuildRoot/Debug/netwatch6.exe"),
    (Join-Path $projectRoot "$BuildRoot/Release/netwatch6.exe"),
    (Join-Path $projectRoot "$BuildRoot/netwatch6.exe")
)
$executable = $candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $executable) {
    throw "netwatch6.exe wurde nicht gefunden. Zuerst scripts/build-and-test.ps1 ausführen."
}

Push-Location $projectRoot
try {
    & $executable --simulate --once
    if ($LASTEXITCODE -ne 0) { throw "NetWatch6-Demolauf fehlgeschlagen." }
    Write-Host "Dashboard: $(Join-Path $projectRoot 'dashboard/index.html')"
} finally {
    Pop-Location
}

