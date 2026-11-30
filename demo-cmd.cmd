@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "fixtures=%~dp0demo-fixtures"
set "outputRoot=%~dp0demo-cmd"

if not exist "%fixtures%\measurements.csv" goto :missing
if not exist "%fixtures%\status.json" goto :missing
if not exist "%fixtures%\uebersicht.txt" goto :missing
if not exist "%~dp0NetWatch6-Demo.html" goto :missing

:selectRun
set "output=%outputRoot%\Lauf-%RANDOM%-%RANDOM%"
if exist "%output%" goto :selectRun
mkdir "%output%" || goto :failed
copy /b "%fixtures%\measurements.csv" "%output%\measurements.csv" >nul || goto :failed
copy /b "%fixtures%\status.json" "%output%\status.json" >nul || goto :failed
copy /b "%~dp0NetWatch6-Demo.html" "%output%\dashboard.html" >nul || goto :failed
> "%output%\netwatch6-demo.log" echo [%DATE% %TIME%] CMD-DEMO: vorbereitete Simulationsdaten exportiert.
if errorlevel 1 goto :failed

echo(
type "%fixtures%\uebersicht.txt" || goto :failed
echo(
echo Ausgaben: "%output%"
echo Dateien: measurements.csv, status.json, dashboard.html, netwatch6-demo.log
exit /b 0

:missing
>&2 echo [Fehler] Demo-Dateien fehlen. Bitte das ZIP vollstaendig entpacken.
exit /b 1

:failed
>&2 echo [Fehler] Die Ausgaben konnten nicht vollstaendig erstellt werden.
>&2 echo Ziel: "%output%"
exit /b 1
