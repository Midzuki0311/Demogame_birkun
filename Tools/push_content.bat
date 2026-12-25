@echo off
set GIT_TERMINAL_PROMPT=0
set GCM_INTERACTIVE=never
cd /d D:\Birkun\Birkun
git config core.autocrlf false
git config http.postBuffer 524288000
call :one Content/Birkun/Props "Props"
call :one Content/Birkun/People "People"
call :one Content/Birkun "City, cars, weapons, sounds"
call :one Content "Template content"
echo ALL DONE
exit /b
:one
git add %1
git commit -q -m %2
git push origin main
echo pushed %1 code %ERRORLEVEL%
exit /b
