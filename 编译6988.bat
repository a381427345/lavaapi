@echo off

echo #define _USE_DEVICE_TYPE    1   //0:名人6xxx, 1:步步高9288, 2:PSP>define_device.h
echo #define _USE_9288T          1   //0:9288, 1:9288T/6988/A6>>define_device.h
echo #define _USE_9288T_IO       0   //0:6988/A6>>define_device.h

call make_app.bat
