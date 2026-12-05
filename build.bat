@echo on
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo Failed to initialize the Visual Studio build environment.
    exit /b 1
)
set "AGI_SRC=%~dp0"
set "OBJ_DIR=%AGI_SRC%build\obj"
if not exist "%OBJ_DIR%" mkdir "%OBJ_DIR%"
del /Q "%OBJ_DIR%\*.obj" 2>nul

set "CFLAGS=/nologo /O2 /D_CRT_SECURE_NO_WARNINGS /W0"
echo Compiling...

pushd "%OBJ_DIR%"
for %%F in ("%AGI_SRC%*.c") do (
    cl.exe %CFLAGS% /c "%%F" /Fo"%%~nF.obj"
    if errorlevel 1 (
        echo Compilation failed: %%F
        popd
        exit /b 1
    )
)
popd

echo.
echo Linking...
set "LFLAGS=/nologo /OUT:%AGI_SRC%agi.exe"
link.exe %LFLAGS% "%OBJ_DIR%\*.obj"
if errorlevel 1 (
    echo Linking failed.
    exit /b 1
)
echo.
echo Built %AGI_SRC%agi.exe
