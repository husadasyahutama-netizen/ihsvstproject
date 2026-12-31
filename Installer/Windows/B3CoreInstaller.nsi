; ---------------------------------------------------------------------------
; B3-Core Virtual Tonewheel Organ — Windows installer (NSIS 3.x, Unicode)
;
; Dikompilasi oleh CMake lewat Installer/Windows/build_installer.cmake dengan
; define berikut:
;   APP_VERSION    versi aplikasi, mis. 0.1.0
;   ARTIFACTS_DIR  direktori <build>/B3CorePlugin_artefacts (path Windows)
;   CONFIG         konfigurasi build, mis. Release
;   OUT_FILE       path lengkap file setup yang dihasilkan
; ---------------------------------------------------------------------------

!ifndef APP_VERSION
  !define APP_VERSION "0.1.0"
!endif
!ifndef CONFIG
  !define CONFIG "Release"
!endif
!ifndef ARTIFACTS_DIR
  !error "ARTIFACTS_DIR belum didefinisikan; jalankan lewat target CMake B3CoreInstaller."
!endif
!ifndef OUT_FILE
  !define OUT_FILE "B3-Core-${APP_VERSION}-Win64-Setup.exe"
!endif

!define APP_NAME       "B3-Core"
!define COMPANY_NAME   "B3Core"
!define REG_KEY        "Software\Microsoft\Windows\CurrentVersion\Uninstall\B3-Core"
!define VST3_SRC       "${ARTIFACTS_DIR}\${CONFIG}\VST3\B3-Core.vst3"
!define STANDALONE_SRC "${ARTIFACTS_DIR}\${CONFIG}\Standalone\B3-Core.exe"

Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma

Name "${APP_NAME} ${APP_VERSION}"
Caption "${APP_NAME} ${APP_VERSION} Setup"
BrandingText "${COMPANY_NAME} - ${APP_NAME}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\${COMPANY_NAME}\${APP_NAME}"
RequestExecutionLevel admin
ShowInstDetails show
ShowUninstDetails show

!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "x64.nsh"

!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_NOAUTOCLOSE
!define MUI_UNFINISHPAGE_NOAUTOCLOSE

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Indonesian"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName"     "${APP_NAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName"     "${COMPANY_NAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "${APP_NAME} Windows Installer"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion"     "${APP_VERSION}"

; InstallDirRegKey tidak menghormati SetRegView 64, jadi baca InstallDir manual.
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP|MB_OK "B3-Core memerlukan Windows 64-bit (x64)."
    Abort
  ${EndIf}
  SetRegView 64
  ReadRegStr $INSTDIR HKLM "${REG_KEY}" "InstallDir"
  !insertmacro MUI_LANGDLL_DISPLAY
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "B3-Core" SEC_MAIN
  SetRegView 64
  SetShellVarContext all
  SetOverwrite on

  ; 1) Aplikasi Standalone
  SetOutPath "$INSTDIR"
  File "${STANDALONE_SRC}"

  ; 2) Plugin VST3 (seluruh isi folder bundle, termasuk Contents\ dan moduleinfo.json)
  SetOutPath "$COMMONFILES64\VST3\B3-Core.vst3"
  File /r "${VST3_SRC}\*.*"

  ; 3) Pintasan Start Menu (semua pengguna)
  CreateDirectory "$SMPROGRAMS\${APP_NAME}"
  CreateShortcut "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk" "$INSTDIR\B3-Core.exe"
  CreateShortcut "$SMPROGRAMS\${APP_NAME}\Uninstall ${APP_NAME}.lnk" "$INSTDIR\Uninstall.exe"

  ; 4) Entri Apps & Features / Add or Remove Programs (registry view 64-bit)
  WriteRegStr HKLM "${REG_KEY}" "DisplayName"     "${APP_NAME} (Virtual Tonewheel Organ)"
  WriteRegStr HKLM "${REG_KEY}" "DisplayVersion"  "${APP_VERSION}"
  WriteRegStr HKLM "${REG_KEY}" "Publisher"       "${COMPANY_NAME}"
  WriteRegStr HKLM "${REG_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${REG_KEY}" "InstallDir"      "$INSTDIR"
  WriteRegDWORD HKLM "${REG_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${REG_KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKLM "${REG_KEY}" "EstimatedSize" "$0"

  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
  SetRegView 64
  SetShellVarContext all

  Delete "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk"
  Delete "$SMPROGRAMS\${APP_NAME}\Uninstall ${APP_NAME}.lnk"
  RMDir "$SMPROGRAMS\${APP_NAME}"

  RMDir /r "$COMMONFILES64\VST3\B3-Core.vst3"
  Delete "$INSTDIR\B3-Core.exe"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  DeleteRegKey HKLM "${REG_KEY}"
SectionEnd
