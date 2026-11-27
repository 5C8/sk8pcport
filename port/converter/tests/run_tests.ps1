# Runs every self test of the converter and leaves the reports in tests/reports.
#   tests\run_tests.ps1 [-Data skate1\data] [-Exe ..\build\sk8convert.exe] [-Census <dir>]
param(
    [string]$Data = "skate1\data",
    [string]$Exe = (Join-Path $PSScriptRoot "..\build\sk8convert.exe"),
    [string]$Census = ""
)
$ErrorActionPreference = "Stop"
$reports = Join-Path $PSScriptRoot "reports"
New-Item -ItemType Directory -Force $reports | Out-Null
$temp = Join-Path ([System.IO.Path]::GetTempPath()) "sk8conv_tests"
$failed = @()

function Run($name, [string[]]$cmdArgs) {
    Write-Host "== $name"
    & $Exe @cmdArgs --quiet --report (Join-Path $reports "$name.txt") | Select-Object -First 12
    if ($LASTEXITCODE -ne 0) { $script:failed += $name }
}

Run "refpack-test" @("refpack-test")
Run "typedesc-test" @("typedesc-test")
Run "big-test" @("big-test", $Data, "--temp", $temp)
Run "arena-test" @("arena-test", $Data)
Run "swap-test" @("swap-test", $Data)
if ($Census -ne "") { Run "census" @("census", $Data, "--out", $Census) }

# The converter must refuse (exit code 1) while undescribed types remain; this run only records
# which types block. Once every type is described it must exit 0.
Write-Host "== convert --dry-run (blocking types)"
& $Exe convert $Data (Join-Path $temp "out") --dry-run --quiet --report (Join-Path $reports "convert-dry-run.txt") | Select-Object -First 3

if ($failed.Count) { Write-Host "FAILED: $($failed -join ', ')"; exit 1 }
Write-Host "all self tests passed"
