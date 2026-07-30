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
YiCore/                 Shared framework pinned and managed by west
modules/hal/st/         Generated workspace checkout of YiHAL-ST
modules/lib/lwrb/       Generated LwRB checkout
modules/debug/          Generated SEGGER RTT checkout
bootloader/mcuboot/     Generated MCUboot checkout
yi-manifest.yml         Reproducible external-module declaration
west.yml                Active west module groups for this product
```

## Clone

```powershell
git clone https://github.com/Don-207/YiECG.git
cd YiECG
python -m pip install west
python -m west init -l .
python -m west update
```

For an existing checkout:

```powershell
python -m pip install west
python -m west init -l .
python -m west update
```

`yi update` delegates to west. `west.yml` enables the ST, serial, debug, and
bootloader groups and disables HPMicro, so only YiHAL-ST, LwRB, SEGGER RTT,
and MCUboot are active. YiCore owns their URLs and revisions in
`YiCore/yi-modules.yml`. The generated `modules/` and `bootloader/`
directories are not committed. Refresh the resolved active manifest after an
intentional revision change:

```powershell
.\yi.cmd manifest freeze
```

## Firmware build

Open `firmware/projects/keil/ECG.uvprojx` with Keil MDK-ARM and build the
`ECG` target. The production application references shared sources and
generators below the pinned west-managed `YiCore/` project and ST support below
`modules/hal/st/`.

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
the pinned revision in `west.yml` intentionally, then run:

```powershell
python -m west update
```

Commit the new `west.yml` revision only after firmware and host tests pass.
