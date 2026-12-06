# Build the browser version of Nametry with Emscripten.
#
#   powershell -ExecutionPolicy Bypass -File web\build.ps1
#
# Output: web\dist\index.html + nametry.js (the wasm is embedded in the js,
# so index.html also opens directly from disk).
# The original sources in ..\src are used unmodified.
param([string]$Emsdk = $(if ($env:EMSDK) { $env:EMSDK } else { 'C:\emsdk' }))

$ErrorActionPreference = 'Stop'
$web   = $PSScriptRoot
$src   = Join-Path $web '..\src' | Resolve-Path
$shim  = Join-Path $web 'shim'
$shell = Join-Path $web 'shell'
$build = Join-Path $web 'build'
$dist  = Join-Path $web 'dist'

# Emscripten environment
$env:EMSDK_QUIET = '1'
. (Join-Path $Emsdk 'emsdk_env.ps1') | Out-Null

New-Item -ItemType Directory -Force $build, $dist | Out-Null
Remove-Item "$build\*" -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$build\src" | Out-Null

# Copy the game sources, except the SoundIL SDK header which the shim
# replaces (a quoted #include always finds the file next to the source first).
Get-ChildItem $src -Include *.c, *.h -File -Recurse |
  Where-Object { $_.Name -ne 'il_sound.h' } |
  Copy-Item -Destination "$build\src"

# Embed the MML files (ASCII) for sound.js
$mml = [ordered]@{}
foreach ($n in 'gov_bgm', 'game_bgm', 'rank_bgm', 'ntr_se') {
  $mml[$n] = [IO.File]::ReadAllText((Join-Path $src "$n.mml"), [Text.Encoding]::GetEncoding(932))
}
$json = $mml | ConvertTo-Json -Compress
[IO.File]::WriteAllText("$build\mml_data.js", "window.NAMETRY_MML = $json;`n")

$common = @('-O2', '-std=gnu89', "-I$shim", '-include', "$shim\ww.h")
$objs = @()
foreach ($f in 'nametry', 'gamemng', 'titlemng', 'prefmng', 'dispmng', 'soundmng', 'sincos') {
  $extra = @('-w')
  if ($f -eq 'nametry') { $extra += '-Dmain=nametry_main' }
  & emcc @common @extra -c "$build\src\$f.c" -o "$build\$f.o"
  if ($LASTEXITCODE) { throw "compile failed: $f.c" }
  $objs += "$build\$f.o"
}
& emcc @common -Wall -c "$shim\ww_shim.c" -o "$build\ww_shim.o"
if ($LASTEXITCODE) { throw 'compile failed: ww_shim.c' }
$objs += "$build\ww_shim.o"

& emcc -O2 @objs -o "$dist\index.html" `
  --shell-file "$shell\shell.html" `
  --pre-js "$build\mml_data.js" --pre-js "$shell\sound.js" `
  -sASYNCIFY -sSINGLE_FILE -sENVIRONMENT=web `
  '-sEXPORTED_FUNCTIONS=_main,_ww_render,_ww_save' `
  '-sEXPORTED_RUNTIME_METHODS=HEAPU8'
if ($LASTEXITCODE) { throw 'link failed' }

Write-Host "Built: $dist\index.html"
