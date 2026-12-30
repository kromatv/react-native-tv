; Installs the app for the user who opens this, with no question and no administrator, and starts
; it. `/S` installs without a window, as an update does, and starts the app only with `/R` or when it
; had to close it. An app it cannot unpack or cannot close stays as it was.
;
; `src/windows/installer.ts` defines APP_ID, APP_NAME, APP_VERSION, APP_EXECUTABLE, APP_DIR,
; APP_ICON and OUTPUT, and REPLACED_APP for an app that takes the place of another.

Unicode true
ManifestDPIAware true
ManifestSupportedOS Win10
RequestExecutionLevel user
SetCompressor /SOLID lzma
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

Function .onInit
  ${IfNot} ${AtLeastWin10}
  ${OrIfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "${APP_NAME} needs Windows 10 or 11, 64-bit." /SD IDOK
    SetErrorLevel 1
    Quit
  ${EndIf}
  !insertmacro RunAlone
  StrCpy $AppIsWanted 1
  ${If} ${Silent}
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/R" $1
    ${If} ${Errors}
      StrCpy $AppIsWanted 0
    ${EndIf}
  ${EndIf}
FunctionEnd

Function StartApp
  ${If} $AppIsWanted = 1
  ${AndIf} ${FileExists} "$INSTDIR\${APP_EXECUTABLE}"
    Exec '"$INSTDIR\${APP_EXECUTABLE}"'
  ${EndIf}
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
