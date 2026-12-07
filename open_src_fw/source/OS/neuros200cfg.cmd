/* bobris: memory map and kernel sections (OS=own). */
-stack 0x200
-priority
MEMORY {
   PAGE 1:   USERREGS:   origin = 0x60,          len = 0x1a
   PAGE 0:   VECT:       origin = 0x7f80,        len = 0x80
   PAGE 1:   IDATA:      origin = 0xc0,          len = 0x5100
   PAGE 0:   IPROG:      origin = 0x53c0,        len = 0x2210
   PAGE 1:   DARAM4_7:   origin = 0x8000,        len = 0x7ffe
   PAGE 0:   FLASH32K_0: origin = 0x3c8000,      len = 0x8000
   PAGE 0:   PFLASH0:    origin = 0x6c8000,      len = 0x2000
   PAGE 0:   PFLASH1:    origin = 0x6e8000,      len = 0x2000
   PAGE 0:   PFLASH2:    origin = 0x708000,      len = 0x2000
   PAGE 0:   PFLASH3:    origin = 0x728000,      len = 0x2000
   PAGE 0:   PFLASH4:    origin = 0x748000,      len = 0x2000
   PAGE 0:   PFLASH5:    origin = 0x768000,      len = 0x2000
   PAGE 0:   PFLASH6:    origin = 0x788000,      len = 0x2000
   PAGE 0:   PFLASH7:    origin = 0x7a8000,      len = 0x2000
   PAGE 0:   FLASH32K_1: origin = 0x448000,      len = 0x8000
   PAGE 1:   MEMD_CONST: origin = 0x75d0,        len = 0x900
   PAGE 1:   MEMD_DATA:  origin = 0x7ed0,        len = 0xb0
   PAGE 0:   MEMP_CONST: origin = 0x75d0,        len = 0x900
   PAGE 0:   MEMP_DATA:  origin = 0x7ed0,        len = 0xb0
   PAGE 0:   MEMP_SHARED: origin = 0x38000,      len = 0x8000
   PAGE 0:   SARAM0_3:   origin = 0x28000,       len = 0x7000
   PAGE 0:   PFLASH8:    origin = 0x7c8000,      len = 0x2000
   PAGE 0:   PFLASH9:    origin = 0x7e8000,      len = 0x2000
   PAGE 0:   SRAM0:      origin = 0x58000,       len = 0x8000
   PAGE 0:   SRAM1:      origin = 0x78000,       len = 0x2000
   PAGE 0:   SRAM3:      origin = 0x138000,      len = 0x8000
   PAGE 1:   SYS_STACK:  origin = 0x51c0,        len = 0x200
   PAGE 0:   SARAM0_3SHARED: origin = 0x2f000,   len = 0x1000
   PAGE 1:   HACK_STK:   origin = 0x80,          len = 0x40
   PAGE 0:   FLASH32K_2: origin = 0x4c8000,      len = 0x8000
   PAGE 0:   FLASH32K_3: origin = 0x548000,      len = 0x8000
   PAGE 0:   FLASH32K_4: origin = 0x5c8000,      len = 0x8000
   PAGE 0:   FLASH32K_5: origin = 0x648000,      len = 0x8000
}
SECTIONS {
        .hwi_vec: {} > VECT PAGE 0
        .bios:    {} > IPROG PAGE 0
        .sysinit: {} > SRAM0 PAGE 0
        .sysdata: {} > IDATA PAGE 1
        .sysstk:  {} > IDATA PAGE 1
        .sysheap: {} > IDATA PAGE 1
        .stack: {
            GBL_stackbeg = .;
            . += 0x200;
            GBL_stackend = 0x53be;
        } > SYS_STACK PAGE 1
}
