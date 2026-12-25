@echo off
cd /d D:\Birkun\Game
"C:\Program Files\7-Zip\7z.exe" a -tzip -mx=1 -v1900m Upload\Birkun_Windows.zip BirKun > D:\Birkun\Tools\zip_log.txt 2>&1
echo code %ERRORLEVEL% >> D:\Birkun\Tools\zip_log.txt
