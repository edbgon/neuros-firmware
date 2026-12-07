@echo off

mkdir h:\firmware
del  h:\firmware\woid.hex
copy ..\..\..\source\debugflasher\debug\woid_flash.hex h:\firmware\woid.hex
