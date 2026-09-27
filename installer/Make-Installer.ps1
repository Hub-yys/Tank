# One-click installer builder (thin wrapper around the project root's package.ps1).
# Lives in installer/ next to tank.iss so that it is version-controlled -- dist/ is
# git-ignored and gets wiped whenever someone cleans build artifacts.
#
# Usage:
#   double-click  Make-Installer.bat     -> auto next patch version
#   Make-Installer.bat 2.0.0             -> explicit version
#
# package.ps1 does the real work (Release build -> dist\staging -> TankSetup-<ver>.exe).
# This script only adds version selection, so a double-click never silently overwrites
# an installer.
#
# NOTE: keep Write-Host strings ASCII. Windows PowerShell 5.1 reads this BOM-less UTF-8
# file as ANSI(GBK), so Chinese in printed output shows up as mojibake in the console.
# Chinese comments are fine -- the parser never prints them.

param([string]$Version = '')

$ErrorActionPreference = 'Stop'
$Root   = Split-Path -Parent $PSScriptRoot          # installer\ sits one level under the project root
$Engine = Join-Path $Root 'package.ps1'
$Iss    = Join-Path $PSScriptRoot 'tank.iss'
if (-not (Test-Path $Engine)) { Write-Host "[FAIL] not found: $Engine" -ForegroundColor Red; exit 1 }

# ---- baseline version ------------------------------------------------------
# tank.iss has '#ifndef MyVersion / #define MyVersion "1.0.0"' -- that default is the
# documented fallback for both Inno and package.ps1, so use it as the floor. Scanning
# dist\ alone would restart at 0.0.1 every time somebody cleans the output folder.
function Get-BaselineVersion {
    if (Test-Path $Iss) {
        $hit = Select-String -Path $Iss -Pattern 'MyVersion\s+"(\d+\.\d+\.\d+)"' | Select-Object -First 1
        if ($hit) { return $hit.Matches[0].Groups[1].Value }
    }
    return '0.0.0'
}

if (-not $Version) {
    $max = Get-BaselineVersion
    $from = 'installer/tank.iss'
    Get-ChildItem (Join-Path $Root 'dist\TankSetup-*.exe') -ErrorAction SilentlyContinue | ForEach-Object {
        if ($_.Name -match '^TankSetup-(\d+\.\d+\.\d+)\.exe$' -and [version]$Matches[1] -gt [version]$max) {
            $max = $Matches[1]
            $from = 'dist'
        }
    }
    $p = $max.Split('.')
    $Version = '{0}.{1}.{2}' -f $p[0], $p[1], ([int]$p[2] + 1)
    Write-Host "auto version  : $Version  (base $max from $from)"
}

Write-Host "project root  : $Root"
Write-Host "build engine  : $Engine"
Write-Host ""

# ---- run the existing pipeline --------------------------------------------
# child process on purpose: package.ps1 calls `exit 1` on failure, which must not
# take this script (or the double-clicked window) down with it
& powershell -NoProfile -ExecutionPolicy Bypass -File $Engine -Version $Version
if ($LASTEXITCODE -ne 0) { Write-Host "[FAIL] package.ps1 exit $LASTEXITCODE" -ForegroundColor Red; exit 1 }

$exe = Join-Path $Root ("dist\TankSetup-$Version.exe")
if (-not (Test-Path $exe)) { Write-Host "[FAIL] no installer produced: $exe" -ForegroundColor Red; exit 1 }
$gi = Get-Item $exe
Write-Host ""
Write-Host ("done          : {0}  ({1:N1} MB)" -f $gi.FullName, ($gi.Length / 1MB)) -ForegroundColor Green
