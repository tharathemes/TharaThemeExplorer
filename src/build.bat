@echo off
set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" (
  echo .NET Framework 4 C# compiler was not found.
  exit /b 1
)
set "SCRIPT_DIR=%~dp0"
set "OUT=%SCRIPT_DIR%bin\Release\TharaThemeExplorer.exe"
set "ICON=%SCRIPT_DIR%Resources\TharaThemeExplorer.ico"
set "RESDIR=%SCRIPT_DIR%Resources"
if not exist "%SCRIPT_DIR%bin\Release" mkdir "%SCRIPT_DIR%bin\Release"

pushd "%SCRIPT_DIR%"
"%CSC%" /target:winexe /platform:anycpu /optimize+ /debug:pdbonly /win32icon:"%ICON%" /win32manifest:app.manifest ^
  /reference:System.dll /reference:System.Core.dll /reference:System.Drawing.dll /reference:System.Windows.Forms.dll /reference:System.Management.dll ^
  /resource:"%RESDIR%\logo.png",logo.png ^
  /resource:"%RESDIR%\Navigation\x86.dll",Thara.Navigation.x86.dll ^
  /resource:"%RESDIR%\Navigation\x64.dll",Thara.Navigation.x64.dll ^
  /resource:"%RESDIR%\Navigation\arm64.dll",Thara.Navigation.arm64.dll ^
  /out:"%OUT%" ^
  Properties\AssemblyInfo.cs ^
  Core\NativeMethods.cs ^
  Core\ThemeColors.cs ^
  Core\ThemeColorSync.cs ^
  Core\RegOpt.cs ^
  Core\ShellHelper.cs ^
  Core\CustomNavigation.cs ^
  Core\SettingsBackup.cs ^
  Core\TypographyHelper.cs ^
  Core\Watcher.cs ^
  Core\NavigationStyle.cs ^
  Core\ToolbarConfig.cs ^
  Core\ToolbarLayoutState.cs ^
  Forms\NavigationOptions.cs ^
  UI\ToggleSwitch.cs ^
  UI\SegmentedControl.cs ^
  UI\ThumbnailSelector.cs ^
  UI\PillButton.cs ^
  UI\CommonControls.cs ^
  UI\FolderBox.cs ^
  UI\FontPicker.cs ^
  UI\TabStrip.cs ^
  UI\CardPanel.cs ^
  UI\CommandColorBox.cs ^
  UI\ToolbarLayoutBox.cs ^
  UI\ColumnsCard.cs ^
  UI\HeaderPanel.cs ^
  UI\UnavailableTabOverlay.cs ^
  UI\OptionMiniPreview.cs ^
  UI\CustomNavBarPreview.cs ^
  Forms\MainForm.cs ^
  Forms\CustomPathDialog.cs ^
  Program.cs
set "BUILD_ERROR=%ERRORLEVEL%"
popd
exit /b %BUILD_ERROR%
