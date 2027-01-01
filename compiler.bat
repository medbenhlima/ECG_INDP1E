@echo off
gcc -Wall -Wextra -std=c99 -Iinclude src\*.c -o ecg.exe -lm -lws2_32
if errorlevel 1 (
    echo.
    echo *** Erreur de compilation ***
    pause
    exit /b 1
)
echo Compilation reussie : lancez ecg.exe (l'application s'ouvre dans le navigateur)
