# YiECG Firmware Layout

Function: define the non-duplicating multi-image and multi-toolchain structure.  
Author: Don  
Date: 2026-07-27  
Version: 1.0.0

```text
firmware/
├─ common/                 STM32Cube shared startup support and HAL glue
├─ images/
│  ├─ application/        ECG product logic and image configuration
│  ├─ bootloader/         boot image delta only
│  └─ test/               board-test image delta only
├─ projects/
│  ├─ keil/               Keil project metadata
│  └─ gcc/                one CMake entry selected by YIECG_IMAGE
├─ linker/                toolchain-specific memory descriptions
└─ build/                 ignored build output
```

`common/` and the YiCore submodule are compiled by every image; they are not
copied into each image. An image directory contains only its entry, DTS,
version, and image-specific business logic.

Example GCC configure command:

```powershell
cmake -S firmware/projects/gcc -B firmware/build/gcc-application `
  -DCMAKE_TOOLCHAIN_FILE=firmware/projects/gcc/arm-none-eabi.cmake `
  -DYIECG_IMAGE=application
cmake --build firmware/build/gcc-application
```

When GCC is not on `PATH`, additionally set `ARM_GCC_ROOT` and, if required by
the distribution, `ARM_GCC_PREFIX`.

The application links its vector table at `0x0800C200`, behind MCUboot's
512-byte primary-slot image header. Package its raw `.bin` with imgtool before
flashing or delivering it to the secondary slot. This configuration uses a
SHA-256 integrity TLV without a signing key.

Keil/ARMClang is the primary firmware toolchain. Build the application with
`projects/keil/ECG.uvprojx` and MCUboot with
`projects/keil/MCUboot.uvprojx`; GCC remains a secondary validation path.
The application post-build generates `ECG.factory.bin/.hex` for direct
primary-slot programming and `ECG.upgrade.bin` for UART upgrades. Use
`projects/jlink/flash-yiecg.jlink` to program Bootloader and App together.
