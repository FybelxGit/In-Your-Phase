; In-Your-Phase installer for Windows (64-bit), built with NSIS (also on Linux).
;   makensis -DVERSION=0.1.0 -DDIST=<folder with VST3\> -DOUTFILE=<file> inyourphase.nsi
Unicode true
ManifestDPIAware true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!define COMPANY "Fybel Audio"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\In-Your-Phase"
Name "In-Your-Phase ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${COMPANY}\In-Your-Phase"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "In-Your-Phase ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "In-Your-Phase"
VIAddVersionKey /LANG=1033 "CompanyName" "${COMPANY}"
VIAddVersionKey /LANG=1033 "FileDescription" "In-Your-Phase Installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "AGPL-3.0"
!define MUI_ICON "inyourphase.ico"
!define MUI_UNICON "inyourphase.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "$(WTitle)"
!define MUI_WELCOMEPAGE_TEXT "$(WText)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(FTitle)"
!define MUI_FINISHPAGE_TEXT "$(FText)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "English"
LangString WTitle ${LANG_GERMAN} "In-Your-Phase ${VERSION} installieren"
LangString WTitle ${LANG_ENGLISH} "Install In-Your-Phase ${VERSION}"
LangString WText ${LANG_GERMAN} "Dieser Assistent installiert das Effekt-Plug-in In-Your-Phase als VST3 in den Standardordner, den jede DAW automatisch durchsucht.$\r$\n$\r$\nSchließe deine DAW vor der Installation."
LangString WText ${LANG_ENGLISH} "This wizard installs the effect In-Your-Phase as a VST3 into the standard folder that every DAW scans.$\r$\n$\r$\nPlease close your DAW first."
LangString FTitle ${LANG_GERMAN} "In-Your-Phase ist installiert"
LangString FTitle ${LANG_ENGLISH} "In-Your-Phase is installed"
LangString FText ${LANG_GERMAN} "Das Plug-in liegt in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. In-Your-Phase steht dann bei den Effekten. Lege es auf die Mixer-Spur mit dem Sub oder 808 und gib ihm die Kick als Sidechain."
LangString FText ${LANG_ENGLISH} "The plug-in is in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. In-Your-Phase is then listed with the effects. Put it on the mixer track of your sub or 808 and give it the kick as sidechain."
LangString SVst ${LANG_GERMAN} "VST3-Plug-in"
LangString SVst ${LANG_ENGLISH} "VST3 plug-in"
LangString Need64 ${LANG_GERMAN} "In-Your-Phase benötigt ein 64-Bit-Windows."
LangString Need64 ${LANG_ENGLISH} "In-Your-Phase needs 64-bit Windows."
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(Need64)"
    Abort
  ${EndIf}
  SetRegView 64
  ${If} $LANGUAGE != ${LANG_GERMAN}
    StrCpy $LANGUAGE ${LANG_ENGLISH}
  ${EndIf}
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "!$(SVst)" S1
  SectionIn RO
  RMDir /r "$COMMONFILES64\VST3\In-Your-Phase.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${DIST}\VST3\In-Your-Phase.vst3"
  SetFileAttributes "$COMMONFILES64\VST3\In-Your-Phase.vst3\desktop.ini" SYSTEM
  SetFileAttributes "$COMMONFILES64\VST3\In-Your-Phase.vst3" SYSTEM
  SetOutPath "$INSTDIR"
  File "inyourphase.ico"
  WriteUninstaller "$INSTDIR\Uninstall In-Your-Phase.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "In-Your-Phase ${VERSION}"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "${COMPANY}"
  WriteRegStr HKLM "${KEY}" "DisplayIcon" "$INSTDIR\inyourphase.ico"
  WriteRegStr HKLM "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${KEY}" "UninstallString" '"$INSTDIR\Uninstall In-Your-Phase.exe"'
  WriteRegDWORD HKLM "${KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\In-Your-Phase.vst3"
  Delete "$INSTDIR\inyourphase.ico"
  Delete "$INSTDIR\Uninstall In-Your-Phase.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\${COMPANY}"
  DeleteRegKey HKLM "${KEY}"
SectionEnd
