@echo off
echo building > D:\Birkun\Tools\build_log.txt
call "D:\UE_5.8\Engine\Build\BatchFiles\Build.bat" BirkunEditor Win64 Development -Project="D:\Birkun\Birkun\Birkun.uproject" -WaitMutex -NoHotReload >> D:\Birkun\Tools\build_log.txt 2>&1
echo exit code %ERRORLEVEL% >> D:\Birkun\Tools\build_log.txt
