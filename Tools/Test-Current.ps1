# Win64 Development. Repeated rendered startup, no external modules or editor.
param(
    [Parameter(Mandatory=$true)][string]$Game,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [int]$Passes=2
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$exe=(Resolve-Path -LiteralPath $Game).Path
$folder=[IO.Path]::GetFullPath($OutputRoot,$PWD.Path)
if(Test-Path -LiteralPath $folder){throw "Choose a new output directory"}
if($Passes -lt 1 -or $Passes -gt 5){throw 'Use 1 to 5 passes'}
New-Item -ItemType Directory -Path $folder | Out-Null

# Mean absolute RGB differences in fixed regions of identical camera cuts.
function Compare-CurrentRegion($First,$Second,$X,$Y,$Width,$Height){
    $total=0
    $samples=0
    for($i=$X;$i -lt $X+$Width;$i+=4){
        for($j=$Y;$j -lt $Y+$Height;$j+=4){
            $a=$First.GetPixel($i,$j)
            $b=$Second.GetPixel($i,$j)
            $total+=[Math]::Abs([int]$a.R-$b.R)+[Math]::Abs([int]$a.G-$b.G)+[Math]::Abs([int]$a.B-$b.B)
            $samples++
        }
    }
    return [Math]::Round($total/(3*$samples),3)
}
for($i=1;$i -le $Passes;$i++){
    $user=Join-Path $folder "run$i"
    New-Item -ItemType Directory -Path $user | Out-Null
    $log=Join-Path $user "run.log"
    $options=@('-ArenaPhoto=7','-NoSound','-NoMessaging','-unattended','-nosplash','-windowed',
        '-RenderOffscreen','-ForceRes','-ResX=1920','-ResY=1080','-NoScreenMessages',
        ('-UserDir="' + $user + '"'),('-abslog="' + $log + '"'),'-ExecCmds="t.MaxFPS 120"')
    $p=Start-Process -FilePath $exe -ArgumentList $options -WindowStyle Hidden -PassThru
    if(!$p.WaitForExit(150000)){throw "Timeout. Check $log"}
    $logs=Get-Content -LiteralPath $log -Raw
    if($p.ExitCode -or $logs -match 'Fatal error|: Error: |Ensure condition failed|Failed to compile|default material will be used' -or
       $logs -notmatch 'WHITE rotors=2' -or $logs -notmatch 'TIDE water noCollision=1'){throw "Check $log"}
    $levels=[regex]::Matches($logs,'WHITE surface z=(-?[\d.]+) bounds=[\d.]+ compile=0 pso=0')
    if($levels.Count -ne 27 -or (($levels[0..2]|ForEach-Object {$_.Groups[1].Value}) -join '/') -ne '-65.0/120.0/300.0'){throw "Level sequence missing"}
    $pictures=@(Get-ChildItem -LiteralPath (Join-Path $user 'Saved/Study') -Filter '*.png'|Sort-Object Name)
    if($pictures.Count -ne 27){throw 'Missing pictures'}
    $imgs=@{}
    try{
        foreach($k in 1,2,3,5,6,27){
            $img=[Drawing.Bitmap]::new($pictures[$k-1].FullName)
            $imgs[$k]=$img
            if($img.Width -ne 1920 -or $img.Height -ne 1080){throw 'Resolution changed'}
        }
        $dry=Compare-CurrentRegion $imgs[1] $imgs[3] 1100 946 445 129
        $moving=Compare-CurrentRegion $imgs[3] $imgs[27] 1100 946 445 129
        $wheel=Compare-CurrentRegion $imgs[3] $imgs[27] 1130 231 277 317
        $wall=Compare-CurrentRegion $imgs[3] $imgs[27] 763 245 105 170
        $ramp=Compare-CurrentRegion $imgs[5] $imgs[6] 440 758 800 290
        "Pass $i, 27 frames. RGB delta lake=$dry waves=$moving rotor=$wheel wall=$wall ramp=$ramp"
        if($dry -lt 14 -or $moving -lt 3 -or $wheel -lt 3 -or $wall -gt 3 -or $ramp -lt 14){throw 'Inspect render and animation'}
    }finally{
        foreach($img in $imgs.Values){$img.Dispose()}
    }
}
'CURRENT PASS'
