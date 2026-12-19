@echo off
setlocal
if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" (set "NAV_ARCH=x86") else if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" (set "NAV_ARCH=x64") else if /i "%VSCMD_ARG_TGT_ARCH%"=="arm64" (set "NAV_ARCH=arm64") else (
  echo Run this script from an x86, x64 or ARM64 Visual Studio Native Tools prompt.
  exit /b 1
)
set "NAV_SRC=%~dp0"
set "NAV_OUT=%NAV_SRC%..\Resources\Navigation"
set "NAV_OBJ=%TEMP%\TharaNavBuild-%RANDOM%-%RANDOM%"
mkdir "%NAV_OBJ%" || exit /b 1
pushd "%NAV_OBJ%" || exit /b 1
cl /nologo /O2 /MT /std:c++17 /EHsc /LD /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 ^
  "%NAV_SRC%Navigation.cpp" "%NAV_SRC%ClassicBand.cpp" "%NAV_SRC%ClassicToolbar.cpp" "%NAV_SRC%ToolbarSettings.cpp" "%NAV_SRC%FileActions.cpp" "%NAV_SRC%Modern.cpp" ^
  /link /DEF:"%NAV_SRC%Navigation.def" /OUT:"%NAV_OUT%\%NAV_ARCH%.dll" ^
  kernel32.lib user32.lib gdi32.lib advapi32.lib comctl32.lib ole32.lib uuid.lib runtimeobject.lib shell32.lib uxtheme.lib dwmapi.lib
set "NAV_RC=%ERRORLEVEL%"
popd
rmdir /s /q "%NAV_OBJ%"
exit /b %NAV_RC%
