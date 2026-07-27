<!--
File: README.md
Function: Describe the standalone YiECG product repository and its build workflow.
Author: Don
Date: 2026-07-27
Version: 1.0.0
-->

# YiECG

YiECG is the product repository for the STM32F103RCT6 five-lead ECG board.
It keeps product firmware, PCB configuration, the Qt monitor, captures, and
release binaries independent from the shared YiCore framework.

## Repository layout

```text
firmware/               Shared firmware plus application/bootloader/test images
boards/ECG-Board/       Product PCB DeviceTree description
Tools/ECGMonitor/       Qt host application, tests, captures, and runtime
YiCore/                 Shared framework pinned as a Git submodule
```

## Clone

```powershell
git clone --recurse-submodules https://github.com/Don-207/YiECG.git
```

For an existing checkout:

```powershell
git submodule update --init --recursive
```

## Firmware build

Open `firmware/projects/keil/application/ECG.uvprojx` with Keil MDK-ARM and
build the `ECG` target. The production application references shared sources
and generators below the pinned `YiCore/` submodule.

GCC uses one CMake entry and selects only the image delta:

```powershell
cmake -G "MinGW Makefiles" -S firmware/projects/gcc `
  -B firmware/build/gcc-application `
  -DCMAKE_TOOLCHAIN_FILE=firmware/projects/gcc/arm-none-eabi.cmake `
  -DYIECG_IMAGE=application
cmake --build firmware/build/gcc-application
```

Valid image values are `application`, `bootloader`, and `test`. See
`firmware/README.md` for the layout and toolchain options.

## Host application build

```powershell
cmake -S Tools/ECGMonitor -B Tools/ECGMonitor/build -G Ninja `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.11.1\mingw_64
cmake --build Tools/ECGMonitor/build
ctest --test-dir Tools/ECGMonitor/build --output-on-failure
```

## Updating YiCore

Framework changes do not enter this product automatically. Update and validate
the submodule intentionally:

```powershell
git -C YiCore fetch origin
git -C YiCore checkout <tested-yicore-tag-or-commit>
git add YiCore
```

Commit the new submodule pointer only after the firmware and host tests pass.
