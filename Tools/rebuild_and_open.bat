@echo off
rem Waits for Unreal to close, builds the project and opens it again
set LOG=D:\Birkun\Tools\build_log.txt
echo waiting > "%LOG%"
:wait
tasklist /FI "IMAGENAME eq UnrealEditor.exe" | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  ping -n 3 127.0.0.1 >nul
  goto wait
)
echo building >> "%LOG%"
call "D:\UE_5.8\Engine\Build\BatchFiles\Build.bat" BirkunEditor Win64 Development -Project="D:\Birkun\Birkun\Birkun.uproject" -WaitMutex -NoHotReload >> "%LOG%" 2>&1
echo exit code %ERRORLEVEL% >> "%LOG%"
start "" "D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "D:\Birkun\Birkun\Birkun.uproject"
