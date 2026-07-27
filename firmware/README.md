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

All three images currently use the standalone address `0x08000000`. The
bootloader is only a scaffold; application relocation must be introduced
together with a reviewed flash partition and boot policy.
