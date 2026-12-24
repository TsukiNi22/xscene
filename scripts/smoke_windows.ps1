<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the setup on a real Windows (CI): silent install, --version, --help, a scene written and read in a path
##  with a space and an accent, the window opens and closes, silent uninstall, nothing left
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

function InPath() {
    return ([Environment]::GetEnvironmentVariable("Path", "Machine") -split ";") -contains $folder
}

function Entries() {
    $values = (Get-Item $runKey).GetValueNames()
    return @($entries | Where-Object { $values -contains $_ })
}

$install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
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

# Start-up entries of the user, removed by the uninstaller
Run "auto", "on"
Run "login", "on"
if ((Entries).Count -ne $entries.Count) { throw "start-up entries not written: $(Entries)" }

# The window: still there after a few seconds (a missing dll or plugin ends it at once)
$window = Start-Process -FilePath $exe -ArgumentList "--gui" -PassThru
Start-Sleep -Seconds 8
if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
Stop-Process -Id $window.Id -Force
$window.WaitForExit()
$env:XSCENE_HOME = $previous
Remove-Item -Recurse -Force $work

# The uninstaller runs from a copy of itself and returns at once: the folder is waited for
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
for ($i = 0; $i -lt 60 -and (Test-Path $folder); ++$i) { Start-Sleep -Seconds 1 }
$left = @(@($folder, $menu) + $keys | Where-Object { Test-Path $_ })
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
if (InPath) { throw "left in the PATH: $folder" }
if ((Entries).Count -ne 0) { throw "start-up entries left: $(Entries)" }
Write-Host "setup ok: install, run, uninstall"
exit 0 # else the step takes the code of the last program run
