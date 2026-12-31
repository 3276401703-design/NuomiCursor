@echo off
cd /d "%~dp0"
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  for /f "tokens=*" %%i in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x64
)
where cl >nul 2>nul || (echo Visual Studio C++ x64 tools required & exit /b 1)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File sdk.ps1 || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File page.ps1 || exit /b 1
if not exist "..\dist" mkdir "..\dist"
rc /nologo /fo portable.res portable.rc || exit /b 1
cl /DNUOMI_PORTABLE /Ibuild\native\include /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /DUNICODE /D_UNICODE cat.cpp portable.res /Fe:..\dist\Nuomi.exe /link /MANIFEST:EMBED /SUBSYSTEM:WINDOWS shell32.lib advapi32.lib user32.lib oleacc.lib gdi32.lib ole32.lib oleaut32.lib dcomp.lib dwmapi.lib shlwapi.lib version.lib build\native\x64\WebView2LoaderStatic.lib
