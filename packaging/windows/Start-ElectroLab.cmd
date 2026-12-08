@echo off
setlocal
cd /d "%~dp0"
if not defined ELECTROLAB_QT_BIN if exist "C:\Qt\6.8.3\msvc2022_64\bin\Qt6Widgets.dll" set "ELECTROLAB_QT_BIN=C:\Qt\6.8.3\msvc2022_64\bin"
if not defined ELECTROLAB_QT_BIN (
 echo Introduce la ruta de la carpeta bin de Qt 6.8.3 MSVC x64.
 set /p "ELECTROLAB_QT_BIN=Ruta: "
)
if not exist "%ELECTROLAB_QT_BIN%\Qt6Widgets.dll" (
 echo No se encuentra Qt6Widgets.dll. Consulta LEEME.md.
 pause
 exit /b 1
)
set "PATH=%ELECTROLAB_QT_BIN%;%PATH%"
set "QT_PLUGIN_PATH=%ELECTROLAB_QT_BIN%\..\plugins"
if not defined ELECTROLAB_NGSPICE (
 where ngspice_con.exe >nul 2>nul
 if errorlevel 1 echo Aviso: configura ELECTROLAB_NGSPICE para simular circuitos.
)
"%~dp0electrolab-studio.exe"
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" pause
exit /b %RESULT%
