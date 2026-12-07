-i .\debug\neuros200.out
-map .\build\output\neuros_load.map
-order LS
-boot
-bootorg 4000h
-e 7f80h
ROMS
{
        NEUROS_FLASH:	org = 0h, len = 07fffffh, romwidth = 16
		        files = { .\build\output\neuros_load.hex }
}



