# Training runs of a SK8_PGO=GEN build (cmake/sk8_optimize.cmake): each data root once, for -Seconds,
# killed afterwards (port/sk8pc/pgo_dump.cpp has written the counters every 5 s). Then merge:
#   & "C:\Program Files\LLVM\bin\llvm-profdata.exe" merge -o pgo\sk8pc.profdata <build>\pgo-raw\*.profraw
#
#   tools\pgo\pgo_train.ps1 -Exe out\build\pgogen\sk8pc.exe -Roots C:\r\bam, C:\r\oldtown, C:\r\downtown
#
# A root is a --data directory whose data\debugfe.ini starts the debug front end in free skate at a
# location (docs/perf_profile.md: World=BAM, Location=sp_u1_start / ah_p1_deathrace04_startlocator /
# Fn_Start_Library), with the converted data reachable under it. Rendering settings follow the
# defaults players use (MSAA 4x, anisotropy 16, paced to the refresh rate), at -Size.
param(
  [Parameter(Mandatory = $true)][string]$Exe,
  [Parameter(Mandatory = $true)][string[]]$Roots,
  [int]$Seconds = 150,
  [string]$Size = "1920x1080",
  [string]$WorkDir = "$env:TEMP\sk8pc_pgo_train"
)
New-Item -ItemType Directory -Force "$WorkDir\cfg", "$WorkDir\dumps" | Out-Null
foreach ($root in $Roots) {
  $tag = Split-Path $root -Leaf
  $args = @("--data", $root, "--windowed", "--size", $Size, "--render-size", $Size, "--no-activate", "--offscreen",
            "--no-saves", "--msaa", "4", "--anisotropy", "16", "--no-video-config", "--no-input-config",
            "--config", "$WorkDir\cfg", "--log", "$WorkDir\$tag.log", "--dumps", "$WorkDir\dumps")
  $p = Start-Process -FilePath $Exe -ArgumentList $args -PassThru -WindowStyle Hidden `
         -RedirectStandardError "$WorkDir\$tag.err" -RedirectStandardOutput "$WorkDir\$tag.out"
  Start-Sleep -Seconds $Seconds
  # Only this run's process (other games may be running).
  if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
  "trained $tag (pid $($p.Id))"
}
