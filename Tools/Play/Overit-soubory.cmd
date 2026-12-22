@echo off
setlocal
pushd "%~dp0" || exit /b 2
echo Eternal Arena  /  Priliv  /  Kontrola souboru
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop'; try {" ^
  "if (-not [Environment]::Is64BitOperatingSystem) {throw 'Hra vyzaduje 64bitovy Windows.'}" ^
  "$root=(Get-Location).Path + '\'; $bad=0; $list=Get-Content -LiteralPath 'Soubory.json' -Raw -Encoding UTF8 | ConvertFrom-Json;" ^
  "if (-not $list.'EternalArena.exe') {throw 'Neuplny seznam.'}" ^
  "foreach ($item in $list.PSObject.Properties) {" ^
  "$file=[IO.Path]::GetFullPath($root+$item.Name); if (-not $file.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)) {throw 'Neplatna cesta.'}" ^
  "if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {Write-Host 'Chybi' $item.Name; $bad++}" ^
  "else {$stream=[IO.File]::OpenRead($file); $hash=[Security.Cryptography.SHA256]::Create();" ^
  "try {$value=[BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','')} finally {$stream.Dispose(); $hash.Dispose()};" ^
  "if ($value -ne $item.Value) {Write-Host 'Neshoda' $item.Name; $bad++} } }" ^
  "if ($bad) {Write-Host 'Rozbal cely ZIP znovu do nove slozky.'; exit 1}; Write-Host 'Vsechny soubory hry souhlasi.';" ^
  "$sys = if ([Environment]::Is64BitProcess) {'System32'} else {'Sysnative'};" ^
  "foreach ($lib in 'MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll') {" ^
  "if (-not (Test-Path -LiteralPath (Join-Path $env:SystemRoot ($sys+'\'+$lib)))) {" ^
  "Write-Host 'Chybi' $lib 'pro x64. Podivej se do Jak-hrat.txt, cast Prvni spusteni.'; exit 3 } };" ^
  "Write-Host 'Zakladni knihovny Visual C++ x64 jsou pritomne.'; exit 0" ^
  "} catch {Write-Host 'Kontrolu nelze dokoncit.' $_.Exception.Message; exit 2}"
set "rc=%errorlevel%"
popd
if /I not "%~1"=="--batch" pause
exit /b %rc%
