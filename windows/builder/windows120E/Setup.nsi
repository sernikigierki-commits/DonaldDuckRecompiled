Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!ifndef PAYLOAD
 !error "PAYLOAD must name the audited relocatable builder directory"
!endif
!ifndef OUTPUT
 !error "OUTPUT must name a NEW Setup.exe checkpoint"
!endif
Name "DonaldPCRecomp Windows Builder"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\DonaldPCRecomp\Builder"
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 32
ShowInstDetails show
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "Install the self-contained DonaldPCRecomp builder for Windows x64.$\r$\n$\r$\nThe builder imports your original game discs and prepares the native game. Python, compilers and Wine are not required."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Builder.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Open the game builder"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "Windows x64 is required."
  Abort
 ${EndIf}
FunctionEnd
Section "Builder"
 SetOutPath "$INSTDIR"
 File /r /x __pycache__ /x logs /x builder-ui.png "${PAYLOAD}\*"
 CreateDirectory "$SMPROGRAMS\DonaldPCRecomp"
 CreateShortcut "$SMPROGRAMS\DonaldPCRecomp\Game Builder.lnk" "$INSTDIR\Builder.exe"
SectionEnd
