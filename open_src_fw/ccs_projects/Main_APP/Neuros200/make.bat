@echo off

REM Following to build hex file for noload part.
..\..\buildtools\emuflash .\private_source\neuros200.cmd

call c:\ti\c5400\cgtools\bin\cl500.exe -@debug.lkf

call c:\ti\c5400\cgtools\bin\hex500.exe .\build\neuros_noload.cmd


REM Following to build hex file for load part.
..\..\buildtools\emuflash .\private_source\neuros200.cmd

call c:\ti\c5400\cgtools\bin\cl500 -@debug.lkf
call c:\ti\c5400\cgtools\bin\hex500.exe .\build\neuros_load.cmd

REM Merge two hex files into one.

..\..\buildtools\hexmerger .\build\output\neuros_load.hex .\build\output\neuros_noload.hex .\build\output\neuros200.hex


REM Generate image file.
..\..\buildtools\image.exe .\build\image.cmd
copy .\build\output\neuros_flash.hex .\build\output\neurosx.hex
del .\build\output\neuros_flash.hex
..\..\buildtools\hexmerger ..\..\..\source\basicboot\debug\basicboot.hex .\build\output\neurosx.hex .\build\output\neuros_flashall.hex
del .\build\output\neurosx.hex


..\..\buildtools\word2byte .\build\output\neuros_flashall.hex .\build\output\neuros_flashall_prog.hex
..\..\buildtools\bootversion.exe .\build\output\neuros_flashall.hex
copy .\build\output\neuros_flashall.hex ..\..\..\source\debugflasher\debug\woid_flash.hex