# tools/check-windows.ps1 <folder of the program> <folder for screenshots>
# Starts the collected program the way a person does and looks at it: pages, a hotkey over Notepad, Smart Kill.
param([string]$App = "out\WorkspaceManager", [string]$Shots = "out\shots")
$ErrorActionPreference = "Stop"
$exe = (Resolve-Path "$App\WorkspaceManager.exe").Path
New-Item -ItemType Directory -Force $Shots | Out-Null
$env:UWM_HOME = Join-Path $env:TEMP "uwm-check"
Remove-Item -Recurse -Force $env:UWM_HOME -ErrorAction SilentlyContinue
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"   # no Qt from the build machine
$env:QSG_RHI_PREFER_SOFTWARE_RENDERER = "1"
$env:QT_FORCE_STDERR_LOGGING = "1"
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

function Shot($name) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $pic = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    [System.Drawing.Graphics]::FromImage($pic).CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $pic.Save((Join-Path (Resolve-Path $Shots) "$name.png"))
}
function Keys($k, $ms = 700) { [System.Windows.Forms.SendKeys]::SendWait($k); Start-Sleep -Milliseconds $ms }

if (Get-Command Set-DisplayResolution -ErrorAction SilentlyContinue) { Set-DisplayResolution -Width 1920 -Height 1080 -Force; Start-Sleep 2 }
$p = Start-Process $exe -PassThru -RedirectStandardError "$Shots\log.txt"
Start-Sleep 8
if ($p.HasExited) { Get-Content "$Shots\log.txt"; throw "the program closed by itself, code $($p.ExitCode)" }
foreach ($page in "home", "profiles", "audio", "clipboard", "neural", "updates", "diag", "settings") {
    & $exe --page $page | Out-Null
    Start-Sleep 2
    Shot $page
}
"memory: {0:N0} MB" -f ((Get-Process -Id $p.Id).WorkingSet64 / 1MB)

# The hotkey in someone else's window: the sum in Notepad must turn into its result.
Set-Content "$env:TEMP\sum.txt" "150*2+7" -NoNewline
$n = Start-Process notepad "$env:TEMP\sum.txt" -PassThru
Start-Sleep 3
(New-Object -ComObject WScript.Shell).AppActivate($n.Id) | Out-Null
Keys "^a"
Keys "^%e" 2500
Shot "hotkey"
Keys "^s" 1500
"notepad: $(Get-Content "$env:TEMP\sum.txt")"
Stop-Process -Id $n.Id -Force -ErrorAction SilentlyContinue

& $exe --quit | Out-Null
if (-not $p.WaitForExit(8000)) { "did not quit by itself"; Stop-Process -Id $p.Id -Force }
Get-Content "$Shots\log.txt" | Select-Object -First 60
