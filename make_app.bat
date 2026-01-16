@echo off

for /f "tokens=* delims= " %%i in ('findstr /m /c:" main(" /c:" main(" *.c') do (
	set TARGET=%%~ni
)

if "%TARGET%"==""	set TARGET=LavaApp
set APP_NAME=%TARGET%
if exist %TARGET%.exe del /q %TARGET%.exe

if not exist build mkdir build
if not exist build/Down.lds copy /b ..\Down_Common\Down.lds build\Down.lds
if not exist build/Makefile copy /b ..\Down_Common\Makefile build\Makefile
cd build
path=..\..\..\gnu33
make clean TARGET=%TARGET%
make TARGET=%TARGET%

..\..\apmk\gen_ap_kf2 -module 520 -icon1 ..\ico_app.bin -icon2 ..\..\apmk\ico2.bin -name %APP_NAME% -i %TARGET%.bin -o ..\%TARGET%.exe
cd ..

if not exist build\%TARGET%.bin del /q %TARGET%.exe
if exist %TARGET%.exe copy /y %TARGET%.exe M:\ÏµÍ³\³ÌÐò\.
pause