@echo off
rem Joins the two biggest files of the project (the map and the sky) and puts them in their places
cd /d "%~dp0"
copy /b big.zip.* big.zip >nul || goto bad
tar -xf big.zip -C .. || goto bad
del big.zip
echo Done. Now open Birkun.uproject
pause
exit /b 0
:bad
echo Something went wrong. All the files big.zip.001 and so on must lie next to this one.
pause
exit /b 1
