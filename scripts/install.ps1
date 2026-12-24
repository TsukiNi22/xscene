<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  install.ps1

File Description:
##  Install xscene on Windows from its zip (release or local), without administrator: files, PATH, Start menu
#>
[CmdletBinding()]
param(
    [string]$Zip = "",                  # local xscene-windows-x64.zip (default: the folder of this script, else the latest release)
    [string]$Repo = "TsukiNi22/xscene",
    [string]$Prefix = "$env:LOCALAPPDATA\Programs\xscene",
    [switch]$Uninstall
)
$ErrorActionPreference = "Stop"

function Say([string]$Text) { Write-Host "xscene " -ForegroundColor Blue -NoNewline; Write-Host $Text }
$StartMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\xscene"
$RunKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run"

# ===== Uninstall =====
if ($Uninstall) {
    Get-Process xscene -ErrorAction SilentlyContinue | Stop-Process -Force
    Remove-ItemProperty -Path $RunKey -Name "xscene", "xscene-login" -ErrorAction SilentlyContinue
    Remove-Item -Recurse -Force $Prefix, $StartMenu -ErrorAction SilentlyContinue
    $path = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ -and $_ -ne $Prefix }
    [Environment]::SetEnvironmentVariable("Path", ($path -join ";"), "User")
    Say "removed (scenes and settings stay in $env:LOCALAPPDATA\xscene)"
    exit 0
}

# ===== Files =====
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Zip -and (Test-Path (Join-Path $here "xscene.exe"))) {
    $source = $here                     # run from the extracted zip
} else {
    if (-not $Zip) {
        Say "downloading the latest release of $Repo"
        $Zip = Join-Path $env:TEMP "xscene-windows-x64.zip"
        # The newest release carrying the zip (pre-releases included: releases/latest skips them)
        $asset = Invoke-RestMethod "https://api.github.com/repos/$Repo/releases" | ForEach-Object { $_.assets } |
            Where-Object { $_.name -eq "xscene-windows-x64.zip" } | Select-Object -First 1
        if (-not $asset) { throw "No xscene-windows-x64.zip in the releases of $Repo" }
        Invoke-WebRequest $asset.browser_download_url -OutFile $Zip
    }
    $extract = Join-Path $env:TEMP "xscene-install"
    Remove-Item -Recurse -Force $extract -ErrorAction SilentlyContinue
    Expand-Archive -Path $Zip -DestinationPath $extract -Force
    $source = (Get-ChildItem $extract -Recurse -Filter xscene.exe | Select-Object -First 1).DirectoryName
}
Get-Process xscene -ErrorAction SilentlyContinue | Stop-Process -Force
New-Item -ItemType Directory -Force $Prefix | Out-Null
Copy-Item -Recurse -Force (Join-Path $source "*") $Prefix
Say "files in $Prefix"

# ===== PATH =====
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if (($userPath -split ";") -notcontains $Prefix) {
    [Environment]::SetEnvironmentVariable("Path", "$userPath;$Prefix", "User")
    Say "added to the PATH (new terminals): xscene --help"
}

# ===== Shortcuts =====
$shell = New-Object -ComObject WScript.Shell
New-Item -ItemType Directory -Force $StartMenu | Out-Null
$link = $shell.CreateShortcut((Join-Path $StartMenu "xscene.lnk"))
$link.TargetPath = Join-Path $Prefix "xscene.exe"
$link.Arguments = "--gui"
$link.WorkingDirectory = $Prefix
$link.Description = "Save a working setup and bring it back"
$link.WindowStyle = 7                   # minimized console (the window is the Qt one)
$link.Save()
Say "installed: $(& (Join-Path $Prefix 'xscene.exe') --version)"
