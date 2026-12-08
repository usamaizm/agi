@echo off
setlocal

set "AGI_SRC=%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Could not locate Visual Studio Installer vswhere.exe.
    exit /b 1
)

set "VSROOT="
for /f "tokens=*" %%I in ('"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%I"
if not defined VSROOT (
    echo No Visual Studio installation with the x64 C++ toolchain was found.
    exit /b 1
)

call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
    echo Failed to initialize the Visual Studio x64 build environment.
    exit /b 1
)

python "%AGI_SRC%build_support\check_source_manifest.py"
if errorlevel 1 (
    echo Source manifest or generated files are stale.
    exit /b 1
)

python "%AGI_SRC%build_support\build_msvc.py"
if errorlevel 1 (
    echo MSVC build failed.
    exit /b 1
)

endlocal
