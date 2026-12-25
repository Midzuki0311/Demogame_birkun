@echo off
call "D:\UE_5.8\Engine\Build\BatchFiles\Build.bat" BirkunEditor Win64 Development -Project="D:\Birkun\Birkun\Birkun.uproject" -WaitMutex -NoHotReload > "D:\Birkun\Tools\build_log.txt" 2>&1
echo exit code %ERRORLEVEL% >> "D:\Birkun\Tools\build_log.txt"
"D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Birkun\Birkun\Birkun.uproject" -run=pythonscript -script=D:\Birkun\Tools\job_c.py -unattended -nosplash -abslog=D:\Birkun\Tools\v10\job.log
call "D:\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="D:\Birkun\Birkun\Birkun.uproject" -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="D:\Birkun\Game\Release" -unattended -utf8output -nop4 -prereqs -nodebuginfo > "D:\Birkun\Tools\package_log.txt" 2>&1
echo exit code %ERRORLEVEL% >> "D:\Birkun\Tools\package_log.txt"
