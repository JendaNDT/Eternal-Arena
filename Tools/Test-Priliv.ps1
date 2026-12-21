# Pass the real Development game binary (not the small bootstrap executable).
param(
    [Parameter(Mandatory=$true)][string]$Game,
    [switch]$Measure,
    [switch]$Pictures
)
$ErrorActionPreference = 'Stop'
$binary = (Resolve-Path -LiteralPath $Game).Path
if ($binary -notlike '*\EternalArena\Binaries\Win64\EternalArena.exe') {
    throw 'Expected Windows\EternalArena\Binaries\Win64\EternalArena.exe'
}
$outputDir = Join-Path (Split-Path -Parent $PSScriptRoot) 'Generated'
[void][System.IO.Directory]::CreateDirectory($outputDir)

function Invoke-PrilivTrial([string]$Name,[string]$Flags,[string]$Expected) {
    $log = Join-Path $outputDir ("{0}-{1}.log" -f $Name,[guid]::NewGuid().ToString('N'))
    $argsList = @('-NoSound','-unattended','-nosplash','-RenderOffscreen','-windowed',
        '-ResX=1920','-ResY=1080','-ForceRes','-NoScreenMessages',('-abslog="' + $log + '"'),$Flags)
    $proc = Start-Process -FilePath $binary -ArgumentList $argsList -PassThru -WindowStyle Hidden
    if (-not $proc.WaitForExit(150000)) { throw "Timeout for $Name. Inspect PID $($proc.Id) and $log." }
    $lines = Get-Content -LiteralPath $log
    $lines | Select-String 'EA_(COMPLETE|REPEAT|RATE|VIEWPORT|BENCH|INPUT_COMPLETE|FAIL|CAPTURE)' | ForEach-Object Line
    if ($proc.ExitCode -ne 0 -or -not ($lines -match $Expected) -or
        ($lines -match 'EA_FAIL|Fatal error|: Error: |Ensure condition failed|Set new viewmode: Wireframe')) {
        throw "$Name failed. Inspect $log"
    }
}
Invoke-PrilivTrial 'motion' '-ArenaTest -ArenaRepeat -nullrhi' 'EA_COMPLETE 1033 checks 0 errors'
Invoke-PrilivTrial 'keys' '-ArenaInput -ExecCmds="t.MaxFPS 60"' 'EA_INPUT_COMPLETE errors=0'
if ($Pictures) {
    Invoke-PrilivTrial 'photo' '-ArenaPhoto=1 -ExecCmds="DisableAllScreenMessages,t.MaxFPS 120"' 'EA_CAPTURE .*Priliv-9.png'
}
if ($Measure) {
    foreach ($hz in 60,120,240) {
        Invoke-PrilivTrial "bench$hz" ('-ArenaBench={0} -ExecCmds="t.MaxFPS {0}"' -f $hz) "EA_BENCH target=$hz "
    }
}
