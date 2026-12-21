@echo off
where pwsh.exe >nul 2>nul
if errorlevel 1 (
    echo Pro spoustec potrebujes PowerShell 7. Rucni spusteni najdes v navodu.
    pause
    exit /b 1
)
pwsh.exe -NoProfile -File "%~dp0Priliv.ps1" -Mode Pripojit
if errorlevel 1 pause
