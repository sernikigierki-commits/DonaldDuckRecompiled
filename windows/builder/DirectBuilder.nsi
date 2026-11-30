Unicode true
!include "LogicLib.nsh"
!include "x64.nsh"
Name "Donald Duck Recompiled Builder"
OutFile "${OUTPUT}"
RequestExecutionLevel user
SilentInstall silent
AutoCloseWindow true
SetCompressor /SOLID lzma
SetCompressorDictSize 32
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "Windows x64 is required."
  SetErrorLevel 1
  Abort
 ${EndIf}
FunctionEnd
Section
 InitPluginsDir
 SetOutPath "$PLUGINSDIR\builder"
 ClearErrors
 File /r "${PAYLOAD}\*"
 IfErrors failed
 ClearErrors
 ExecWait '"$PLUGINSDIR\builder\Builder.exe"' $0
 IfErrors failed
 SetErrorLevel $0
 SetOutPath "$TEMP"
 Goto done
 failed:
 MessageBox MB_ICONSTOP "Could not extract or start the game builder."
 SetErrorLevel 1
 SetOutPath "$TEMP"
 done:
SectionEnd
