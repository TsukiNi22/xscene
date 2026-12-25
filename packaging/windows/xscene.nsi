; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xscene.nsi
;
; File Description:
;;  Windows installer of xscene (NSIS): the files of the bundle, the folder added to the PATH of the machine (the
;;  start-up entries call "xscene"), Start menu, Add or remove programs, uninstaller
;;  makensis -DVERSION=x.y.z -DSOURCE=<bundle folder> -DFILES=<list.nsh> -DOUTFILE=<setup.exe> packaging/windows/xscene.nsi

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!ifndef VERSION
    !define VERSION "0.0.0"
!endif
!ifndef SOURCE
    !error "SOURCE (folder of the bundle: xscene.exe and its dll) is required"
!endif
!ifndef FILES
    !error "FILES (what the uninstaller removes, written by scripts/bundle_windows.sh) is required"
!endif
!ifndef OUTFILE
    !define OUTFILE "xscene-windows-x64-setup.exe"
!endif
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xscene"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run" ; written by "xscene auto on" and "xscene login on"

; The PATH stays a REG_EXPAND_SZ and is never read by NSIS (its strings are cut at 1024 characters)
!define ENVIRONMENT "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
!define READ_PATH "$$p = @((Get-Item '${ENVIRONMENT}').GetValue('Path', '', 'DoNotExpandEnvironmentNames') -split ';' -ne '' -ne '$INSTDIR')"
!define WRITE_PATH "Set-ItemProperty -Path '${ENVIRONMENT}' -Name Path -Type ExpandString -Value"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "xscene ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xscene"
RequestExecutionLevel admin
BrandingText "xscene ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xscene"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xscene installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${SOURCE}\xscene.ico"
!define MUI_UNICON "${SOURCE}\xscene.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\xscene.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--gui"
!define MUI_FINISHPAGE_RUN_TEXT "Start xscene"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xscene needs a 64 bits Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all

    ; An update goes where the program is (InstallDirRegKey would read the 32 bits view); /D= still wins
    ${If} $INSTDIR == "$PROGRAMFILES64\xscene"
        ReadRegStr $0 HKLM "Software\xscene" "InstallDir"
        ${If} $0 != ""
            StrCpy $INSTDIR $0
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xscene" SecMain
    SectionIn RO
    ; A folder of its own or an update: never mixed with files of something else
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "$INSTDIR\xscene.exe"
        MessageBox MB_ICONSTOP "$INSTDIR is not empty: choose a folder of its own for xscene." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}

    nsExec::Exec 'taskkill /F /IM xscene.exe' ; an update: the running one stops first
    Pop $0
    ; The former version removes its own files, so none it alone had stays for good
    ReadRegStr $0 HKLM "Software\xscene" "InstallDir"
    ${If} $0 == $INSTDIR
    ${AndIf} ${FileExists} "$INSTDIR\uninstall.exe"
        WriteRegStr HKLM "Software\xscene" "Update" "1"
        ExecWait '"$INSTDIR\uninstall.exe" /S _?=$INSTDIR'
        DeleteRegValue HKLM "Software\xscene" "Update"
    ${EndIf}
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; PATH of the machine
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} (($$p + '$INSTDIR') -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000

    ; Start menu (minimized console: the window is the Qt one)
    CreateDirectory "$SMPROGRAMS\xscene"
    CreateShortcut "$SMPROGRAMS\xscene\xscene.lnk" "$INSTDIR\xscene.exe" "--gui" "$INSTDIR\xscene.ico" 0 SW_SHOWMINIMIZED
    CreateShortcut "$SMPROGRAMS\xscene\Uninstall xscene.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xscene" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xscene"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xscene"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xscene.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
    nsExec::Exec 'taskkill /F /IM xscene.exe'
    Pop $0
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} ($$p -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
    ; Start-up entries of the user, kept by an update
    ReadRegStr $0 HKLM "Software\xscene" "Update"
    ${If} $0 == ""
        DeleteRegValue HKCU "${RUN_KEY}" "xscene"
        DeleteRegValue HKCU "${RUN_KEY}" "xscene-login"
    ${EndIf}
    Delete "$SMPROGRAMS\xscene\xscene.lnk"
    Delete "$SMPROGRAMS\xscene\Uninstall xscene.lnk"
    RMDir "$SMPROGRAMS\xscene"
    ; Only what was installed, never "RMDir /r": the folder was chosen by the user and may hold other files
    !include "${FILES}"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xscene"
    ; the scenes, settings and records stay in %LOCALAPPDATA%\xscene
SectionEnd
