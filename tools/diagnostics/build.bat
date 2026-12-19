@echo off
set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" (
  echo .NET Framework 4 C# compiler was not found.
  exit /b 1
)
pushd "%~dp0"
"%CSC%" /nologo /target:winexe /platform:anycpu /optimize+ ^
  /reference:System.dll /reference:System.Core.dll /reference:System.Drawing.dll ^
  /reference:System.Windows.Forms.dll /reference:Accessibility.dll ^
  /out:TharaExplorer-Navigation-Diagnostics.exe NavigationDiagnostics.cs
set "BUILD_ERROR=%ERRORLEVEL%"
popd
exit /b %BUILD_ERROR%
