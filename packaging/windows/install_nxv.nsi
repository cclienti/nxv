!include "registerExtension.nsh"



; The name of the installer
Name "NxV"

; The file to write
OutFile "nxv_0_61_setup.exe"

ShowInstDetails show
ShowUninstDetails show

; The default installation directory
InstallDir $PROGRAMFILES\NxV


Page components
Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

;--------------------------------

; The stuff to install
Section "NxV"

  SectionIn RO
  
  ; Set output path to the installation directory.
  
  CreateDirectory $INSTDIR\imageformats
	
  SetOutPath $INSTDIR
  File "nxv\*.exe"
	File "nxv\*.dll"
	File "nxv\*.zip"
	File "nxv\*.ico"
  
  SetOutPath $INSTDIR\imageformats
  File "nxv\imageformats\*.a"
	File "nxv\imageformats\*.dll"

	
	;shortcut
	CreateDirectory "$SMPROGRAMS\NxV"
	CreateShortCut "$SMPROGRAMS\NxV\NxV.lnk" "$INSTDIR\nxv.exe" "" "$INSTDIR\nxv.ico"
	CreateShortCut "$SMPROGRAMS\NxV\Website.lnk" "http://nxv.sourceforge.net"
	CreateShortCut "$SMPROGRAMS\NxV\uninstall.lnk" "$INSTDIR\uninstall.exe"

 
   ; Write the installation path into the registry
  WriteRegStr HKLM SOFTWARE\NxV "Install_Dir" "$INSTDIR"
  
  ; Write the uninstall keys for Windows 
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NxV" "DisplayName" "NxV"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NxV" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NxV" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NxV" "NoRepair" 1 
  
  
	${registerExtension} "$INSTDIR\nxv.exe" ".pgm" "PGM File"
	${registerExtension} "$INSTDIR\nxv.exe" ".png" "PNG File"
	${registerExtension} "$INSTDIR\nxv.exe" ".ppm" "PPM File"
	${registerExtension} "$INSTDIR\nxv.exe" ".pnm" "PNM File"
	
  WriteUninstaller "uninstall.exe"
	
SectionEnd

; Uninstaller

Section "Uninstall"
	
	${unregisterExtension} ".pgm" "PGM File"
	${unregisterExtension} ".png" "PNG File"
	${unregisterExtension} ".ppm" "PPM File"
	${unregisterExtension} ".pnm" "PNM File"
	
  RMDir /r "$INSTDIR"
	RMDir /r $SMPROGRAMS\NxV
	
SectionEnd