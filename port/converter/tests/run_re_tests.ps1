# renderengine lane tests (textures, vertex / index buffers). Reports land in tests/reports.
#   tests\run_re_tests.ps1 [-Data skate1\data] [-Bin ..\build-re]
param(
    [string]$Data = "skate1\data",
    [string]$Bin = (Join-Path $PSScriptRoot "..\build-re")
)
$ErrorActionPreference = "Stop"
$reports = Join-Path $PSScriptRoot "reports"
New-Item -ItemType Directory -Force $reports | Out-Null
$sample = Join-Path ([System.IO.Path]::GetTempPath()) "sk8conv_re_sample"
$exe = Join-Path $Bin "sk8re.exe"
$failed = @()
foreach ($t in @("census", "test", "vertex-stats")) {
    Write-Host "== sk8re $t"
    & $exe $t $Data --quiet --report (Join-Path $reports "re-$t.txt") | Select-Object -First 3
    if ($LASTEXITCODE -ne 0) { $failed += $t }
}
Write-Host "== sk8re sample + re_compare.py (own decoder + SkateToolkit cross-check, contact sheet)"
if (Test-Path $sample) { Remove-Item -Recurse -Force $sample }
& $exe sample $Data --out $sample --sample 6 --quiet
python (Join-Path $PSScriptRoot "re_compare.py") $sample --sheet (Join-Path $PSScriptRoot "..\..\..\docs\census\texture_contact_sheet.png") |
    Tee-Object (Join-Path $reports "re-compare.txt")
# re_compare exits 1 on any difference; the known ones are listed in README.md (renderengine lane)
if ($failed.Count) { Write-Host "FAILED: $($failed -join ', ')"; exit 1 }
Write-Host "renderengine tests done"
