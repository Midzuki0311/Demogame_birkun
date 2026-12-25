@echo off
call "D:\UE_5.8\Engine\Build\BatchFiles\Build.bat" BirkunEditor Win64 Development -Project="D:\Birkun\Birkun\Birkun.uproject" -WaitMutex -NoHotReload > "D:\Birkun\Tools\build_log.txt" 2>&1
echo exit code %ERRORLEVEL% >> "D:\Birkun\Tools\build_log.txt"
call "D:\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="D:\Birkun\Birkun\Birkun.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="D:\Birkun\Game\Dev" -unattended -utf8output -nop4 -noP4 -prereqs -nodebuginfo > "D:\Birkun\Tools\package_log.txt" 2>&1
echo exit code %ERRORLEVEL% >> "D:\Birkun\Tools\package_log.txt"
