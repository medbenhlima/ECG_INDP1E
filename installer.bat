@echo off
REM ==================================================================
REM  Projet ECG : installation automatique sur un nouveau PC
REM  1) verifie si gcc existe, sinon l'installe avec winget (WinLibs)
REM  2) compile le projet  ->  ecg.exe
REM  A lancer depuis le dossier du projet : double-clic ou  .\installer.bat
REM ==================================================================
cd /d "%~dp0"

echo [1/3] Verification du compilateur gcc...
where gcc >nul 2>nul
if not errorlevel 1 goto compiler

echo gcc introuvable : installation de WinLibs (gcc) avec winget...
where winget >nul 2>nul
if errorlevel 1 (
    echo.
    echo *** winget n'est pas disponible sur ce PC. ***
    echo Installez "App Installer" depuis le Microsoft Store, ou installez
    echo gcc a la main : voir requirements.txt
    pause
    exit /b 1
)
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e --accept-source-agreements --accept-package-agreements --silent

REM La fenetre actuelle ne voit pas encore le nouveau PATH : on l'ajoute a la main.
for /d %%D in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*") do set "PATH=%PATH%;%%D\mingw64\bin"
set "PATH=%PATH%;%LOCALAPPDATA%\Microsoft\WinGet\Links"

where gcc >nul 2>nul
if errorlevel 1 (
    echo.
    echo *** L'installation de gcc a echoue. Fermez cette fenetre, ***
    echo *** rouvrez-en une nouvelle et relancez installer.bat.   ***
    pause
    exit /b 1
)

:compiler
gcc --version | findstr /i "gcc"
echo.
echo [2/3] Compilation du projet...
gcc -Wall -Wextra -std=c99 -Iinclude src\*.c -o ecg.exe -lm -lws2_32
if errorlevel 1 (
    echo *** Erreur de compilation ***
    pause
    exit /b 1
)

echo.
echo [3/3] Termine ! Pour utiliser le projet :
echo    - lancer l'application     :  ecg.exe   (le navigateur s'ouvre tout seul)
echo.
echo (Si "gcc" n'est pas reconnu plus tard dans VS Code, fermez et rouvrez VS Code.)
pause
