<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the setup on a real Windows (CI): silent install, --version, --help, a scene written and read in a path
##  with a space and an accent, a start-up entry disabled and put back, the window opens and closes (setup and zip),
##  silent uninstall, nothing left. Files of the user in the
##  install folder are never deleted (setup and zip), and a folder in use is refused
#>
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Setup)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xscene"
$exe = Join-Path $folder "xscene.exe"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xscene", "HKLM:\Software\xscene"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xscene"
$runKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run"
$entries = "xscene", "xscene-login"

function Run([string[]]$Arguments) {
    & $exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xscene $Arguments failed ($LASTEXITCODE)" }
}

# The window: still there after a few seconds (a missing dll or plugin ends it at once)
function Window([string]$Program) {
    $window = Start-Process -FilePath $Program -ArgumentList "--gui" -PassThru
    Start-Sleep -Seconds 8
    if ($window.HasExited) { throw "the window of $Program closed by itself ($($window.ExitCode))" }
    Stop-Process -Id $window.Id -Force
    $window.WaitForExit()
}

function InPath() {
    return ([Environment]::GetEnvironmentVariable("Path", "Machine") -split ";") -contains $folder
}

function Entries() {
    $values = (Get-Item $runKey).GetValueNames()
    return @($entries | Where-Object { $values -contains $_ })
}

function Install() {
    $install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
    if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
}

# The uninstaller runs from a copy of itself and returns at once: its last registry key is waited for
function Uninstall() {
    Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
    for ($i = 0; $i -lt 60 -and (Test-Path "HKLM:\Software\xscene"); ++$i) { Start-Sleep -Seconds 1 }
}

# A file of someone else in a folder, and a check that it is still there, alone
function Foreign([string]$Path) {
    New-Item -ItemType Directory -Force (Split-Path -Parent $Path) | Out-Null
    Set-Content -LiteralPath $Path -Value "not of xscene"
}

function Kept([string]$Root, [string[]]$Files) {
    $found = @(Get-ChildItem -LiteralPath $Root -Recurse -File -Force)
    if ($found.Count -ne $Files.Count) { throw "in $Root after the removal: $(Get-ChildItem -LiteralPath $Root -Recurse -Name)" }
    foreach ($file in $Files) { if (-not (Test-Path -LiteralPath (Join-Path $Root $file))) { throw "deleted: $file in $Root" } }
}

# A folder in use is refused by the setup and by install.ps1
$other = Join-Path $env:TEMP "xscene-other"
Foreign (Join-Path $other "keep.txt")
$refused = Start-Process -FilePath $Setup -ArgumentList "/S", "/D=$other" -Wait -PassThru
if ($refused.ExitCode -ne 2) { throw "setup over a folder in use: exit $($refused.ExitCode)" }
Kept $other "keep.txt"
if (Test-Path "HKLM:\Software\xscene") { throw "the refused setup wrote in the registry" }
$zip = Join-Path (Split-Path -Parent $Setup) "xscene-windows-x64.zip"
$script = Join-Path $PSScriptRoot "install.ps1"
& $script -Zip $zip -Prefix $other
if ($LASTEXITCODE -ne 2) { throw "install.ps1 over a folder in use: exit $LASTEXITCODE" }
Kept $other "keep.txt"

# The zip: installed, a file added, removed: only that file stays
$prefix = Join-Path $env:TEMP "xscene zip é"
& $script -Zip $zip -Prefix $prefix
& (Join-Path $prefix "xscene.exe") "--version"
if ($LASTEXITCODE -ne 0) { throw "the program of the zip failed ($LASTEXITCODE)" }
$env:XSCENE_HOME = Join-Path $env:TEMP "xscene zip home"
Window (Join-Path $prefix "xscene.exe")
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $env:XSCENE_HOME
Remove-Item Env:XSCENE_HOME
Foreign (Join-Path $prefix "keep.txt")
# An update removes what only the former version had
Set-Content -LiteralPath (Join-Path $prefix "former.dll") -Value "of a former version"
Add-Content -LiteralPath (Join-Path $prefix "installed.txt") -Value "former.dll"
& $script -Zip $zip -Prefix $prefix
if (Test-Path -LiteralPath (Join-Path $prefix "former.dll")) { throw "left by the update: former.dll" }
& $script -Prefix $prefix -Uninstall
Kept $prefix "keep.txt"
Remove-Item -Recurse -Force $other, $prefix

Install
if (-not (Test-Path $exe)) { throw "not installed: $exe" }
if (-not (InPath)) { throw "not in the PATH: $folder" }
Run "--version"
Run "--help"

# A scene written then read again, in a folder with a space and an accent
$work = Join-Path $env:TEMP "xscene smoke é"
$previous = $env:XSCENE_HOME
$env:XSCENE_HOME = $work
Run "new", "work"
if (-not (Get-ChildItem $work -Recurse -Filter "work.toml")) { throw "no scene written in: $work" }
if (((& $exe "list") -join "`n") -notmatch "work") { throw "the scene is not listed" }
Run "show", "work"
Run "load", "work", "--dry-run" # nothing is opened

# A start-up entry disabled as the Task Manager does it (an odd first byte), then put back
$approved = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"
$probe = "smoke-probe"
function State() {
    if (-not (Test-Path $approved)) { return $null }
    return (Get-ItemProperty $approved).$probe
}
if (-not (Test-Path $runKey)) { New-Item -Path $runKey -Force | Out-Null } # a new account has none
Set-ItemProperty -Path $runKey -Name $probe -Value "cmd.exe /c exit"
Run "startup", "disable", $probe
if (((State) -eq $null) -or (((State)[0] -band 1) -ne 1)) { throw "not disabled for the Task Manager: $(State)" }
Run "startup", "restore"
if ((State) -ne $null -and ((State)[0] -band 1) -ne 0) { throw "not put back: $(State)" }
Remove-ItemProperty -Path $runKey -Name $probe

# Start-up entries of the user, removed by the uninstaller
Run "auto", "on"
Run "login", "on"
if ((Entries).Count -ne $entries.Count) { throw "start-up entries not written: $(Entries)" }
Install # an update over the installed copy keeps them
if ((Entries).Count -ne $entries.Count) { throw "start-up entries lost by the update: $(Entries)" }
if (-not (InPath)) { throw "not in the PATH after the update: $folder" }

Window $exe
$env:XSCENE_HOME = $previous
Remove-Item -Recurse -Force $work

Uninstall
$left = @(@($folder, $menu) + $keys | Where-Object { Test-Path $_ })
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
if (InPath) { throw "left in the PATH: $folder" }
if ((Entries).Count -ne 0) { throw "start-up entries left: $(Entries)" }

# An update over the installed copy is accepted; files added there stay after the uninstall
Install
Install
$added = "keep.txt", "platforms\keep.txt"
foreach ($file in $added) { Foreign (Join-Path $folder $file) }
Uninstall
Kept $folder $added
if (InPath) { throw "left in the PATH: $folder" }
Remove-Item -Recurse -Force $folder

Write-Host "setup ok: install, run, uninstall"
exit 0 # else the step takes the code of the last program run
