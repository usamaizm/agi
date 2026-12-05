@echo on
setlocal

set "AGI_SRC=%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Could not locate Visual Studio Installer vswhere.exe.
    exit /b 1
)

set "VSROOT="
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT (
    echo No Visual Studio installation with the x64 C++ toolchain was found.
    exit /b 1
)

call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 (
    echo Failed to initialize the Visual Studio x64 build environment.
    exit /b 1
)

set "OBJ_DIR=%AGI_SRC%build\obj"
if not exist "%OBJ_DIR%" mkdir "%OBJ_DIR%"
del /Q "%OBJ_DIR%\*.obj" 2>nul

set "CFLAGS=/nologo /O2 /D_CRT_SECURE_NO_WARNINGS /W3"
echo Compiling AGI sources...

pushd "%OBJ_DIR%"
for /f "usebackq tokens=*" %%F in ("%AGI_SRC%build_support\sources.txt") do (
    cl.exe %CFLAGS% /c "%AGI_SRC%%%F" /Fo"%%~nF.obj"
    if errorlevel 1 (
        echo Compilation failed: %AGI_SRC%%%F
        popd
        exit /b 1
    )
)
popd

echo.
echo Linking...
link.exe /nologo /OUT:"%AGI_SRC%agi.exe" "%OBJ_DIR%\*.obj"
if errorlevel 1 (
    echo Linking failed.
    exit /b 1
)

echo.
echo Built "%AGI_SRC%agi.exe"
endlocal
