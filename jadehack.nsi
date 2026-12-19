; JadeHack installer for Windows binaries
;
; This script is based on example1.nsi, but it remember the directory, 
; has uninstall support and (optionally) installs start menu shortcuts.
;
; It's pretty much flagrantly nicked from the 'example' NSIS scripts,
; since I'm learning NSIS only to install this.  :)
;--------------------------------

; The name of the installer
Name "JadeHack 1.22.2"

; The file to write
OutFile "jadehack-1.22.2_setup.exe"

; The default installation directory
InstallDir $PROGRAMFILES\JadeHack

; Registry key to check for directory (so if you install again, it will 
; overwrite the old one automatically)
InstallDirRegKey HKLM "Software\JadeHack" "Install_Dir"

;--------------------------------

; Pages

Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

;--------------------------------

; The stuff to install
Section "JadeHack game files (required)"

  SectionIn RO
  
  ; Set output path to the installation directory.
  SetOutPath $INSTDIR
  
  ; Put files there
  File d:\nh\distro\*.*

  ; create blank 'dumps' directory
  CreateDirectory "$INSTDIR\dumps"
  
  ; Write the installation path into the registry
  WriteRegStr HKLM SOFTWARE\JadeHack "Install_Dir" "$INSTDIR"
  
  ; Write the uninstall keys for Windows
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\JadeHack" "DisplayName" "JadeHack"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\JadeHack" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\JadeHack" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\JadeHack" "NoRepair" 1
  WriteUninstaller "uninstall.exe"
  
SectionEnd

; Optional section (can be disabled by the user)
Section "Start Menu Shortcuts"

  CreateDirectory "$SMPROGRAMS\JadeHack"
  CreateShortCut "$SMPROGRAMS\JadeHack\Uninstall.lnk" "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe" 0
  CreateShortCut "$SMPROGRAMS\JadeHack\JadeHack.lnk" "$INSTDIR\Nethack.exe" "" "$INSTDIR\Nethack.exe" 0
  
SectionEnd

;--------------------------------
; Uninstaller

Section "Uninstall"
  
  ; Remove registry keys
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\JadeHack"
  DeleteRegKey HKLM SOFTWARE\JadeHack

  ; Remove files and uninstaller
  Delete $INSTDIR\*.*
  Delete $INSTDIR\dumps\*.*
  RMDir "$INSTDIR\dumps"

  ; Remove shortcuts, if any
  Delete "$SMPROGRAMS\JadeHack\*.*"

  ; Remove directories used
  RMDir "$SMPROGRAMS\JadeHack"
  RMDir "$INSTDIR"

SectionEnd
