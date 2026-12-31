Unicode true
RequestExecutionLevel user
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\NuomiCursor"
Name "糯米"
OutFile "..\dist\Nuomi-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\NuomiCursor"
VIProductVersion "1.1.0.0"
VIAddVersionKey "ProductName" "糯米"
VIAddVersionKey "FileDescription" "糯米 · Windows 桌面猫咪指针安装程序"
VIAddVersionKey "FileVersion" "1.1.0"
VIAddVersionKey "ProductVersion" "1.1.0"
VIAddVersionKey "LegalCopyright" "NuomiCursor"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "安装糯米桌面指针"
!define MUI_WELCOMEPAGE_TEXT "安装完成后，糯米会跟随鼠标，在拖动文件时用爪子推着图标走。$\r$\n$\r$\n双击桌面的「糯米」，即可启动糯米或恢复系统鼠标。$\r$\n$\r$\n程序仅为当前用户安装。若缺少 WebView2 运行时，将使用微软安装程序联网补装。"
!define MUI_WELCOMEPAGE_BUTTON "安装"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Nuomi.exe"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--show"
!define MUI_FINISHPAGE_RUN_TEXT "立即启动糯米"
!define MUI_FINISHPAGE_TEXT "双击桌面上的「糯米」可切换鼠标。$\r$\n$\r$\nF9    隐藏或显示$\r$\nCtrl + Shift + Q    退出并恢复原指针"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "SimpChinese"

Function .onInit
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_ICONSTOP "请使用 Windows 10 或 11 的 64 位版本。" /SD IDOK
    SetErrorLevel 1
    Abort
  ${EndIf}
FunctionEnd

Section
  SetShellVarContext current
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "..\dist\Nuomi.exe"
  DetailPrint "检查 Microsoft Edge WebView2 运行时"
  ExecWait '"$PLUGINSDIR\Nuomi.exe" --check-runtime' $0
  ${If} ${Errors}
  ${OrIf} $0 != 0
    File "build\installer\MicrosoftEdgeWebview2Setup.exe"
    DetailPrint "正在联网安装 Microsoft Edge WebView2 运行时"
    ExecWait '"$PLUGINSDIR\MicrosoftEdgeWebview2Setup.exe" /silent /install' $0
    ClearErrors
    ExecWait '"$PLUGINSDIR\Nuomi.exe" --check-runtime' $0
    ${If} ${Errors}
    ${OrIf} $0 != 0
      MessageBox MB_ICONSTOP "WebView2 安装失败，请检查网络后重新运行安装程序。" /SD IDOK
      SetErrorLevel 2
      Abort
    ${EndIf}
  ${EndIf}
  ExecWait '"$PLUGINSDIR\Nuomi.exe" --quit' $0
  ${If} $0 != 0
    MessageBox MB_ICONSTOP "请退出正在运行的糯米后重试。" /SD IDOK
    SetErrorLevel 3
    Abort
  ${EndIf}
  Sleep 300
  SetOutPath "$INSTDIR"
  File "..\dist\Nuomi.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\糯米.lnk" "$INSTDIR\Nuomi.exe"
  CreateShortcut "$SMPROGRAMS\糯米.lnk" "$INSTDIR\Nuomi.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "糯米 · 桌面猫咪指针"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\Nuomi.exe"
  WriteRegStr HKCU "${KEY}" "DisplayVersion" "1.1.0"
  WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetShellVarContext current
  IfFileExists "$INSTDIR\Nuomi.exe" 0 cleanup
  ExecWait '"$INSTDIR\Nuomi.exe" --quit' $0
  Sleep 400
  ClearErrors
  Delete "$INSTDIR\Nuomi.exe"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "请先关闭糯米控制面板再卸载。" /SD IDOK
    SetErrorLevel 4
    Abort
  ${EndIf}
  cleanup:
  Delete "$DESKTOP\糯米.lnk"
  Delete "$SMPROGRAMS\糯米.lnk"
  DeleteRegKey HKCU "${KEY}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
