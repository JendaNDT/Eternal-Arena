param(
    [ValidateSet('Souboj','Ctyri','Pripojit','LAN','Host')][string]$Mode = 'Souboj',
    [string]$Windows = $PSScriptRoot,
    [ValidateRange(0,7)][int]$Bots = 0,
    [ValidateRange(1,5)][int]$BotLevel = 3,
    [switch]$ConfigureBots,
    [switch]$Verify
)
$ErrorActionPreference = 'Stop'
$bin = Join-Path $Windows 'EternalArena\Binaries\Win64'
$shipping = Join-Path $bin 'EternalArena-Win64-Shipping.exe'
$game = if (Test-Path -LiteralPath $shipping) { $shipping } else { (Resolve-Path -LiteralPath (Join-Path $bin 'EternalArena.exe')).Path }
$common = @('-NoMessaging','-nosplash','-NoSaveConfig','-NoScreenMessages','-NoSteam')
$children = [System.Collections.Generic.List[System.Diagnostics.Process]]::new()
function Read-ArenaNumber([string]$Label,[int]$Min,[int]$Max,[int]$DefaultValue) {
    do {
        $raw = Read-Host "$Label ($Min–$Max, Enter = $DefaultValue)"
        if ([string]::IsNullOrWhiteSpace($raw)) { return $DefaultValue }
        if ($raw -match '^[0-9]$' -and [int]$raw -ge $Min -and [int]$raw -le $Max) { return [int]$raw }
    } while ($true)
}
if ($ConfigureBots) {
    Write-Host 'PŘÍLIV  /  CLASSIC    1 = sólo   2 = dvě okna   3 = čtyři okna'
    $Mode = @('Host','Souboj','Ctyri')[(Read-ArenaNumber 'Spuštění' 1 3 1)-1]
    $slots = switch ($Mode) { 'Host' {7} 'Souboj' {6} 'Ctyri' {4} }
    $Bots = Read-ArenaNumber 'Počet botů' 1 $slots 3
    $BotLevel = Read-ArenaNumber 'Obtížnost od začátečníka po experta' 1 5 3
}
$server = $Mode -ne 'Pripojit'
$four = $Mode -eq 'Ctyri'
$dual = $Mode -eq 'Souboj' -or $four
$port = 28742

function Read-PrivateIp([string]$Label) {
    $value = (Read-Host $Label).Trim()
    $ip = [System.Net.IPAddress]::Parse($value)
    if ($ip.ToString() -ne $value -or $value -notmatch '^(10\.|192\.168\.|172\.(1[6-9]|2[0-9]|3[01])\.)' -or
        $value -match '\.(0|255)$') { throw 'Použij soukromou IPv4 adresu počítače v domácí síti.' }
    return $value
}

if ($Verify -and $game -eq $shipping) { throw 'Pro sestavu Shipping spusť Zkouska-dema.cmd. Vývojové testy používají sestavu Development.' }
if ($Verify) {
    if (!$dual -and $Mode -ne 'Host') { throw 'Kontrola vyžaduje místní souboj nebo Host.' }
    $udp = [System.Net.Sockets.UdpClient]::new([System.Net.IPEndPoint]::new([System.Net.IPAddress]::Loopback,0))
    $port = $udp.Client.LocalEndPoint.Port
    $udp.Dispose()
    $logs = Join-Path $Windows ('EternalArena\Saved\Launch-' + [guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($logs)
    $common += @('-unattended','-RenderOffscreen','-NoSound','-FORCELOGFLUSH')
}
if ($Mode -eq 'LAN') {
    Write-Host 'Pouze důvěryhodná domácí síť. Oba počítače musí mít stejné první tři části adresy.'
    Write-Host '1   Založit a hrát     2   Připojit se'
    $choice = Read-Host 'Volba'
    if ($choice -notin '1','2') { throw 'Spuštění zrušeno.' }
    $server = $choice -eq '1'
    $local = Read-PrivateIp 'Moje místní IPv4'
    if ($server) {
        if (!$PSBoundParameters.ContainsKey('Bots')) {
            $Bots = Read-ArenaNumber 'Počet botů v LAN, až 8 hráčů celkem' 0 6 0
            if ($Bots) { $BotLevel = Read-ArenaNumber 'Obtížnost' 1 5 3 }
        }
        $remote = $local
        $bytes = [byte[]]::new(8)
        $rng = [Security.Cryptography.RandomNumberGenerator]::Create()
        $rng.GetBytes($bytes)
        $rng.Dispose()
        $env:EA_DUEL_ROOM = [string](100000000000L + [BitConverter]::ToUInt64($bytes,0) % 900000000000L)
        Write-Host "Soupeři předej adresu $local a kód $env:EA_DUEL_ROOM"
    } else {
        $remote = Read-PrivateIp 'IPv4 hostitele'
        $env:EA_DUEL_ROOM = (Read-Host 'Dvanáctimístný kód od hostitele').Trim()
    }
    if ($env:EA_DUEL_ROOM -notmatch '^[1-9][0-9]{11}$' -or
        ($local -replace '\.\d+$','') -ne ($remote -replace '\.\d+$','')) { throw 'Zkontroluj místní adresy a kód.' }
    $common += @("-DuelLAN=$remote","-DuelBind=$local")
}
$windowsCount = if ($four) {4} elseif ($dual -or $Mode -eq 'LAN') {2} else {1}
if ($Bots -and (!$server -or $windowsCount + $Bots -gt 8)) { throw 'Boty vybírá hostitel. Celkem může hrát nejvýš 8 hráčů.' }
$common += "-DuelPort=$port"

function Start-ArenaProcess([string]$Name,[string[]]$Flags) {
    $options = $common + $Flags
    if ($Name -ne 'server') {
        $seat = switch ($Name) {
            'right' { 2 }
            'lowerLeft' { 3 }
            'lowerRight' { 4 }
            default { if ($Mode -eq 'Pripojit') { 2 } else { 1 } }
        }
        $options += "-DuelSeat=$seat"
    }
    $style = 'Normal'
    if ($Name -eq 'server' -or $Verify) { $style = 'Hidden' }
    if ($Verify) {
        $options += ('-abslog="' + (Join-Path $logs "$Name.log") + '"')
        if ($Name -ne 'server') { $options += '-DuelProbe' }
        if ($Bots -and $Name -ne 'server') { $options += @('-BotProbe=540',"-BotObserver=$seat") }
        elseif ($Name -eq 'player') { $options += '-DuelWalk' }
    }
    $child = Start-Process -FilePath $game -WorkingDirectory $Windows -ArgumentList $options -PassThru -WindowStyle $style
    $children.Add($child)
}

try {
    if ($server) {
        Start-ArenaProcess 'server' @('-DuelHost','-nullrhi','-NoSound','-unattended','-ExecCmds="t.MaxFPS 120"',"-Bots=$Bots","-BotLevel=$BotLevel")
        Start-Sleep -Milliseconds 900
        if ($children[0].HasExited) { throw 'Server se nespustil. Ověř adresu a dostupnost portu.' }
    }
    if ($dual) {
        Add-Type -AssemblyName System.Windows.Forms
        $rect = [Windows.Forms.Screen]::PrimaryScreen.WorkingArea
        $half = [math]::Floor($rect.Width/2)
        $w = [int][math]::Min(1600, $half - 28)
        $rows = if ($four) { 2 } else { 1 }
        $h = [int][math]::Min([math]::Floor($rect.Height/$rows)-90, [math]::Floor($w*9/16))
        $y = [int]($rect.Top + ($rect.Height/$rows-$h)/2)
        $x = [int]($rect.Left + ($half-$w)/2)
        $view = @('-DuelJoin','-windowed','-ForceRes',"-ResX=$w","-ResY=$h",'-ExecCmds="t.MaxFPS 60"')
        if ($four) {
            $lower = $y + [int][math]::Floor($rect.Height/2)
            Start-ArenaProcess 'lowerRight' ($view + @("-WinX=$($x+$half)","-WinY=$lower"))
            Start-ArenaProcess 'lowerLeft' ($view + @("-WinX=$x","-WinY=$lower"))
        }
        $view += "-WinY=$y"
        Start-ArenaProcess 'right' ($view + @("-WinX=$($x+$half)",'-DuelPad'))
        Start-Sleep -Milliseconds 400
        Start-ArenaProcess 'left' ($view + @("-WinX=$x"))
    } else {
        Start-ArenaProcess 'player' @('-DuelJoin','-windowed','-ResX=1600','-ResY=900')
    }
    if ($Verify) {
        foreach ($child in $children) {
            if (!$child.WaitForExit(60000) -or $child.ExitCode -ne 0) { throw "Proces selhal. Logy v $logs" }
        }
        $expected = if ($dual) { @{left='DUEL normal ammo=0 weapon=0'; right='DUEL normal ammo=0 weapon=0'} }
                    else { @{player='DUEL solo done weapon=[1-3] stock=(2|5|7) ack=[1-9]'} }
        if ($four) { $expected.lowerLeft = $expected.left; $expected.lowerRight = $expected.right }
        if ($Bots) {
            if (!(Select-String -LiteralPath (Join-Path $logs 'server.log') -Pattern "BOT configured n=$Bots level=$BotLevel ")) { throw 'Server nepoužil zvolený profil.' }
            foreach ($key in @($expected.Keys)) { $expected[$key]='BOT probe done' }
        }
        foreach ($name in $expected.Keys) {
            if (!(Select-String -LiteralPath (Join-Path $logs "$name.log") -Pattern $expected[$name])) {
                throw "Chybí výsledek klienta $name v $logs"
            }
        }
        Write-Host "LAUNCH PASS   $logs"
    } elseif ($Mode -eq 'LAN' -and $server) {
        [void](Read-Host 'Hra běží samostatně. Po předání kódu zavři toto okno klávesou Enter')
    }
} finally {
    if ($Verify) {
        foreach ($child in $children) {
            if (!$child.HasExited) { $child.Kill(); $child.WaitForExit() }
        }
    }
}
