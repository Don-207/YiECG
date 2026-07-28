# YiECG Bootloader

Function: reserve a separately buildable boot image without duplicating the
shared STM32 and YiCore sources.

Author: Don  
Date: 2026-07-27  
Version: 1.0.0

The GCC `bootloader` image selects the YiCore MCUboot STM32F103 entry and the
product flash map. It verifies the MCUboot SHA-256 integrity TLV, performs
scratch-based test swaps, rolls back an unconfirmed image, and jumps to the
primary slot. It intentionally does not contain a public/private key.

The local `main.c` is retained only as a minimal image placeholder for IDE
organization; it is not selected by the GCC MCUboot build.

The primary product project is
`firmware/projects/keil/MCUboot.uvprojx`. It regenerates the bootloader DTS
and build metadata before each ARMClang build.
