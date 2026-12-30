; Installs the app for the user who opens this, with no question and no administrator, and starts
; it. `/S` installs without a window, as an update does, and starts the app only with `/R` or when it
; had to close it. An app it cannot unpack or cannot close stays as it was.
;
; With APP_WINDOW the app shows its own installer instead of this one's window: a copy of it, unpacked
; for that alone without the file APP_WINDOW names, which installs with `/S /SETUP`. Should that window
; not open, this one's does.
;
; `src/windows/installer.ts` defines APP_ID, APP_NAME, APP_VERSION, APP_EXECUTABLE, APP_DIR,
; APP_ICON and OUTPUT, REPLACED_APP for an app that takes the place of another, and
; PACKAGE_CODE, the UpgradeCode of the packages this installer takes the place of.

Unicode true
ManifestDPIAware true
ManifestSupportedOS Win10
RequestExecutionLevel user
!ifdef APP_WINDOW
  ; Packed as one, all of it is unpacked before the first line runs, with a window that says so.
  SetCompressor lzma
!else
  SetCompressor /SOLID lzma
!endif
SetCompressorDictSize 64

!include FileFunc.nsh
!include LogicLib.nsh
!include MUI2.nsh
!include Win\WinError.nsh
!include WinVer.nsh
!include WordFunc.nsh
!include x64.nsh

!define INSTALLED_APPS "Software\Microsoft\Windows\CurrentVersion\Uninstall"
!define UNINSTALL_KEY "${INSTALLED_APPS}\${APP_ID}"
!define START_MENU "$SMPROGRAMS\${APP_NAME}.lnk"
!define DESKTOP_ICON "$DESKTOP\${APP_NAME}.lnk"
!define NEW_FILES "$INSTDIR\update"

Var AppIsWanted
Var AnswersAppWindow

Name "${APP_NAME}"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\${APP_NAME}"
BrandingText "${APP_NAME} ${APP_VERSION}"
AutoCloseWindow true
ShowInstDetails nevershow
ShowUninstDetails nevershow

!define MUI_ICON "${APP_ICON}"
!define MUI_UNICON "${APP_ICON}"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Arabic"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "Japanese"
!insertmacro MUI_LANGUAGE "Korean"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_LANGUAGE "Portuguese"
!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Turkish"

VIProductVersion "0.0.0.0"
VIAddVersionKey /LANG=0 "ProductName" "${APP_NAME}"
VIAddVersionKey /LANG=0 "FileDescription" "${APP_NAME}"
VIAddVersionKey /LANG=0 "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=0 "ProductVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" ""

; Windows keeps the file of a program that runs. The app's window is asked to close, and the
; program is ended where that did not do it in five seconds.
!macro CloseApp prefix
Function ${prefix}CloseApp
  StrCpy $0 0
  ${Do}
    ClearErrors
    ${IfNot} ${FileExists} "$INSTDIR\${APP_EXECUTABLE}"
      ${Break}
    ${EndIf}
    Delete "$INSTDIR\${APP_EXECUTABLE}"
    ${IfNot} ${Errors}
      ${Break}
    ${EndIf}
    ${If} $0 = 0
      FindWindow $1 "${APP_ID}"
      ${If} $1 <> 0
        StrCpy $AppIsWanted 1
        SendMessage $1 ${WM_CLOSE} 0 0 /TIMEOUT=1000
      ${EndIf}
    ${ElseIf} $0 = 25
      nsExec::Exec 'taskkill /F /IM "${APP_EXECUTABLE}"'
      Pop $1
    ${ElseIf} $0 = 50
      SetErrorLevel 2
      Abort
    ${EndIf}
    IntOp $0 $0 + 1
    Sleep 200
  ${Loop}
FunctionEnd
!macroend
!insertmacro CloseApp ""
!insertmacro CloseApp "un."

; An app that is asked to close installs the update it holds, which is not the time for it.
!macro RunAlone
  System::Call 'kernel32::CreateMutexW(p 0, i 0, w "Local\${APP_ID}.installer") p .r0 ?e'
  Pop $0
  ${If} $0 = ${ERROR_ALREADY_EXISTS}
    Quit
  ${EndIf}
!macroend

Function un.onInit
  !insertmacro RunAlone
FunctionEnd

Function StartApp
  ${If} $AppIsWanted = 1
  ${AndIf} $AnswersAppWindow = 0
  ${AndIf} ${FileExists} "$INSTDIR\${APP_EXECUTABLE}"
    Exec '"$INSTDIR\${APP_EXECUTABLE}"'
  ${EndIf}
FunctionEnd

!ifdef APP_WINDOW
; It has a name of its own: CloseApp ends the programs that have the app's.
Function ShowAppWindow
  InitPluginsDir
  SetOutPath "$PLUGINSDIR\app"
  File /r /x "${APP_WINDOW}" "${APP_DIR}/*"
  Rename "$PLUGINSDIR\app\${APP_EXECUTABLE}" "$PLUGINSDIR\app\setup.exe"
  ClearErrors
  ExecWait '"$PLUGINSDIR\app\setup.exe" --setup "$EXEPATH" --app "$INSTDIR\${APP_EXECUTABLE}"' $0
  ${If} ${Errors}
    StrCpy $0 1
  ${EndIf}
  SetOutPath "$TEMP"
  RMDir /r "$PLUGINSDIR\app"
  ; InstallerAnswer in runtime/host/src/installer/InstallerSteps.h.
  ${If} $0 = 0
    SetErrorLevel 0
    Quit
  ${ElseIf} $0 = 3
    SetErrorLevel 1
    Quit
  ${EndIf}
FunctionEnd
!endif

Function .onInit
  ${IfNot} ${AtLeastWin10}
  ${OrIfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "${APP_NAME} needs Windows 10 or 11, 64-bit." /SD IDOK
    SetErrorLevel 1
    Quit
  ${EndIf}
  StrCpy $AppIsWanted 1
  StrCpy $AnswersAppWindow 0
  ${If} ${Silent}
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/R" $1
    ${If} ${Errors}
      StrCpy $AppIsWanted 0
    ${EndIf}
    ClearErrors
    ${GetOptions} $0 "/SETUP" $1
    ${IfNot} ${Errors}
      StrCpy $AnswersAppWindow 1
    ${EndIf}
  !ifdef APP_WINDOW
  ${Else}
    ; Tauri's updater, which asked already: the installer shows how far it is, and no more.
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/P" $1
    ${If} ${Errors}
      Call ShowAppWindow
    ${EndIf}
  !endif
  ${EndIf}
  !insertmacro RunAlone
FunctionEnd

; Puts what is new in the place of what was there, a rename each.
Function TakeNewFiles
  FindFirst $0 $1 "${NEW_FILES}\*"
  ${DoWhile} $1 != ""
    ${If} $1 != "."
    ${AndIf} $1 != ".."
      StrCpy $2 0
      ${Do}
        RMDir /r "$INSTDIR\$1"
        Delete "$INSTDIR\$1"
        ClearErrors
        Rename "${NEW_FILES}\$1" "$INSTDIR\$1"
        ${IfNot} ${Errors}
          ${Break}
        ${EndIf}
        ${If} $2 = 50
          SetErrorLevel 2
          Abort
        ${EndIf}
        IntOp $2 $2 + 1
        Sleep 200
      ${Loop}
    ${EndIf}
    FindNext $0 $1
  ${Loop}
  FindClose $0
FunctionEnd

!ifdef REPLACED_APP
; An uninstaller made by NSIS works from a copy nobody can wait for, unless _? names its directory:
; it then leaves its own file.
Function RemoveReplacedApp
  ReadRegStr $0 HKCU "${INSTALLED_APPS}\${REPLACED_APP}" "UninstallString"
  ${WordFind} $0 '"' "+1" $0
  ${If} $0 != ""
  ${AndIf} ${FileExists} "$0"
    ${GetParent} "$0" $1
    ExecWait '"$0" /S _?=$1'
    Delete "$0"
    RMDir "$1"
  ${EndIf}
FunctionEnd
!endif

!ifdef PACKAGE_CODE
; An app installed for every user of the computer: Windows asks for an administrator, unless
; nobody is there to answer.
Function RemovePackage
  System::Call 'msi::MsiEnumRelatedProductsW(w "${PACKAGE_CODE}", i 0, i 0, w .r1) i .r0'
  ${If} $0 = 0
    ${If} ${Silent}
    ${AndIf} $AnswersAppWindow = 0
      ExecWait 'msiexec.exe /x $1 /qn /norestart'
    ${Else}
      ExecWait 'msiexec.exe /x $1 /passive /norestart'
    ${EndIf}
  ${EndIf}
FunctionEnd
!endif

Section
  RMDir /r "${NEW_FILES}"
  SetOutPath "${NEW_FILES}"
  AllowSkipFiles off
  File /r "${APP_DIR}/*"
  SetOutPath "$INSTDIR"
  Call CloseApp
  Call TakeNewFiles
  RMDir /r "${NEW_FILES}"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  ; An update leaves the shortcuts as their user has them.
  ReadRegStr $0 HKCU "${UNINSTALL_KEY}" "DisplayVersion"
  ${If} $0 == ""
    !ifdef REPLACED_APP
      Call RemoveReplacedApp
    !endif
    !ifdef PACKAGE_CODE
      Call RemovePackage
    !endif
    CreateShortCut "${START_MENU}" "$INSTDIR\${APP_EXECUTABLE}"
    CreateShortCut "${DESKTOP_ICON}" "$INSTDIR\${APP_EXECUTABLE}"
  ${EndIf}

  ${GetSize} "$INSTDIR" "/S=0K" $1 $2 $3
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXECUTABLE}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "EstimatedSize" $1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Function .onInstSuccess
  Call StartApp
FunctionEnd

Function .onInstFailed
  RMDir /r "${NEW_FILES}"
  Call StartApp
FunctionEnd

; What the app keeps for its user stays, so a later install finds it.
Section "Uninstall"
  Call un.CloseApp
  RMDir /r "$INSTDIR\res"
  RMDir /r "$INSTDIR\licenses"
  RMDir /r "${NEW_FILES}"
  RMDir /r "$LOCALAPPDATA\${APP_ID}\updates"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  Delete "${START_MENU}"
  Delete "${DESKTOP_ICON}"
  DeleteRegKey HKCU "${UNINSTALL_KEY}"
SectionEnd
