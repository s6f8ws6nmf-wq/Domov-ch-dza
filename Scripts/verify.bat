@echo off
rem Skompiluje projekt, spusti testy a Python skript (Windows).
rem Pouzitie: set UE_ROOT=C:\Program Files\Epic Games\UE_5.x  &&  Scripts\verify.bat
setlocal
if "%UE_ROOT%"=="" (echo Nastavte UE_ROOT na priecinok s Unreal Engine& exit /b 1)
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "PROJECT=%ROOT%\Panelak.uproject"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"

echo == Build ==
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" PanelakEditor Win64 Development -Project="%PROJECT%" -WaitMutex
if errorlevel 1 exit /b 1

echo == Testy ==
if exist "%ROOT%\Saved\TestReport" rmdir /s /q "%ROOT%\Saved\TestReport"
"%EDITOR%" "%PROJECT%" -ExecCmds="Automation RunTests Panelak;Quit" -unattended -nullrhi -nosplash -stdout -ReportExportPath="%ROOT%\Saved\TestReport"
if errorlevel 1 exit /b 1
findstr /r /c:"\"failed\": *0[^0-9]" "%ROOT%\Saved\TestReport\index.json" >nul
if errorlevel 1 (echo Testy zlyhali& exit /b 1)
findstr /r /c:"\"succeeded\": *[1-9]" "%ROOT%\Saved\TestReport\index.json" >nul
if errorlevel 1 (echo Nezbehol ziadny test& exit /b 1)

echo == Python ==
"%EDITOR%" "%PROJECT%" -run=pythonscript -script="%ROOT%\Scripts\editor\smoke.py" -unattended -nullrhi -nosplash -stdout > "%ROOT%\Saved\python.log" 2>&1
if errorlevel 1 (type "%ROOT%\Saved\python.log"& exit /b 1)
findstr /c:"PANELAK_SMOKE_OK" "%ROOT%\Saved\python.log" >nul
if errorlevel 1 (type "%ROOT%\Saved\python.log"& exit /b 1)

echo OK: vsetko preslo
