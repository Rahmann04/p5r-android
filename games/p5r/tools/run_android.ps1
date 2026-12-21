# One P5R run on the Android device: writes config.txt (the port's defaults plus -Env switches), starts the game,
# waits -Seconds and copies nx.log to private\p5r\runs\<Name>\. Usage:
#   games\p5r\tools\run_android.ps1 -Name a1 -GameUri <persisted SAF content URI> [-GameName file.nsp] [-Seconds 60] [-Env "NX_X=1;NX_Y=2"] [-Serial <adb serial>] [-Keep]
# -Keep leaves the game running.
param(
    [Parameter(Mandatory)][string]$Name,
    [int]$Seconds = 60,
    [string]$Env = "",
    [string]$Serial = "",
    [Parameter(Mandatory)][string]$GameUri,
    [string]$GameName = "game.nsp",
    [string]$KeysPath = "/data/user/0/io.github.rahmann04.p5randroid/files/keys/prod.keys",
    [string]$TitleKeysPath = "",
    [switch]$Keep
)
$ErrorActionPreference = "Continue"
$root = Resolve-Path "$PSScriptRoot\..\..\.."
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"
$dev = if ($Serial) { @("-s", $Serial) } else { @() }
$pkg = "io.github.rahmann04.p5randroid"
$data = "/storage/emulated/0/Persona 5 Royal"
$run = "$root\private\p5r\runs\$Name"
New-Item -ItemType Directory -Force $run | Out-Null

# -Env first: the runtime keeps the first value of a key (setenv without overwrite), so -Env wins over the defaults.
$lines = @($Env -split ";" | Where-Object { $_ -match "=" }) + @("NX_FPS_CAP=30", "NX_HANDHELD=1")
$cfg = "$run\config.txt"
[System.IO.File]::WriteAllText($cfg, ($lines -join "`n") + "`n")
& $adb @dev shell am force-stop $pkg 2>$null
& $adb @dev push $cfg "$data/config.txt" 2>$null | Out-Null
& $adb @dev logcat -c 2>$null
$start = @("shell", "am", "start", "-n", "$pkg/io.github.p5rrecomp.GameActivity",
    "--es", "game_uri", $GameUri, "--es", "game_name", $GameName, "--es", "keys_path", $KeysPath)
if ($TitleKeysPath) { $start += @("--es", "title_keys_path", $TitleKeysPath) }
& $adb @dev @start 2>$null | Out-Null
Start-Sleep -Seconds $Seconds
$alive = & $adb @dev shell pidof $pkg 2>$null
& $adb @dev pull "$data/nx.log" "$run\nx.log" 2>$null | Out-Null
& $adb @dev logcat -d 2>$null | Select-String -Pattern "Adreno|kgsl|DEBUG|F libc|$pkg|CRASH|backtrace" | Out-File -Encoding utf8 "$run\logcat.txt"
if (-not $Keep) { & $adb @dev shell am force-stop $pkg 2>$null }
$n = if (Test-Path "$run\nx.log") { (Get-Content "$run\nx.log" | Measure-Object -Line).Lines } else { 0 }
Write-Host "$Name : process $(if ($alive) { 'alive' } else { 'gone' }), nx.log $n lines"
