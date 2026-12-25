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
$List = Join-Path $Prefix "installed.txt"   # the files copied there: all the removal deletes

# ===== Uninstall =====
if ($Uninstall) {
    Get-Process xscene -ErrorAction SilentlyContinue | Stop-Process -Force
    Remove-ItemProperty -Path $RunKey -Name "xscene", "xscene-login" -ErrorAction SilentlyContinue
    Remove-Item -Recurse -Force $StartMenu -ErrorAction SilentlyContinue
    # Only the listed files, then their folders when nothing else is in them: -Prefix may hold other files
    if (Test-Path -LiteralPath $List) {
        $files = @(Get-Content -LiteralPath $List -Encoding UTF8)
        foreach ($file in $files) { Remove-Item -LiteralPath (Join-Path $Prefix $file) -Force -ErrorAction SilentlyContinue }
        Remove-Item -LiteralPath $List -Force
        $folders = foreach ($file in $files) {
            for ($parent = Split-Path -Parent $file; $parent; $parent = Split-Path -Parent $parent) { $parent }
        }
        $deepest = @($folders | Sort-Object -Unique -Descending | ForEach-Object { Join-Path $Prefix $_ }) + $Prefix
        foreach ($folder in $deepest) {
            if ((Test-Path -LiteralPath $folder) -and -not (Get-ChildItem -LiteralPath $folder -Force)) { Remove-Item -LiteralPath $folder -Force }
        }
    } else {
        Say "no list of installed files in ${Prefix}: nothing deleted there"
    }
    $path = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ -and $_ -ne $Prefix }
    [Environment]::SetEnvironmentVariable("Path", ($path -join ";"), "User")
    Say "removed (scenes and settings stay in $env:LOCALAPPDATA\xscene)"
    exit 0
}

# ===== Files =====
# A folder of its own or an update: never mixed with files of something else
if ((Test-Path -LiteralPath $Prefix) -and (Get-ChildItem -LiteralPath $Prefix -Force) -and -not (Test-Path -LiteralPath (Join-Path $Prefix "xscene.exe"))) {
    Say "$Prefix is not empty: choose a folder of its own"
    exit 2
}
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
Push-Location -LiteralPath $source
$files = @(Get-ChildItem -Recurse -File | Resolve-Path -Relative | ForEach-Object { $_ -replace '^\.\\', '' })
Pop-Location
# What an older version installed and this one does not have is removed, then its folders left empty
if (Test-Path -LiteralPath $List) {
    foreach ($file in @(Get-Content -LiteralPath $List -Encoding UTF8 | Where-Object { $files -notcontains $_ })) {
        Remove-Item -LiteralPath (Join-Path $Prefix $file) -Force -ErrorAction SilentlyContinue
        for ($parent = Split-Path -Parent $file; $parent; $parent = Split-Path -Parent $parent) {
            $folder = Join-Path $Prefix $parent
            if ((Test-Path -LiteralPath $folder) -and -not (Get-ChildItem -LiteralPath $folder -Force)) { Remove-Item -LiteralPath $folder -Force }
        }
    }
}
$files | Where-Object { $_ -ne "installed.txt" } | Sort-Object -Unique | Set-Content -LiteralPath $List -Encoding UTF8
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
