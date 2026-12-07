% This is a development header file for the application
% image.exe
% T. Johnson, 6/27/02

% Here's the map filename
-o .\build\output\neuros_image.map

% Here's the output filename
-O .\build\output\neuros_flash.hex

% Here's the bootloader filename
-b ..\..\boot_loader\boot100\build\output\boot100.hex

% Here's the bootloader text
-B Boot, v1.0, 6/27/02

% Here's the manufacturing test code filename
-m .\build\mfg.hex

% Here's the manufacturing test text
-M Test, v1.0, 6/13/02

% Here's the application filename
-a .\build\output\neuros200.hex

% Here's the applicaiton text
-A App, v1.0, 6/27/02

% Here's the location of the beginning of the boot block
-s 4000

% Here's the location of the beginning of the data
% Originally it was 5C0000, changed to free up 128KW.
-S 3C0000
