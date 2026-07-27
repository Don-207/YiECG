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
applications/ECG/       ECG firmware and Keil project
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

Open `applications/ECG/MDK-ARM/ECG.uvprojx` with Keil MDK-ARM and build the
`ECG` target. The project references shared sources and generators below the
pinned `YiCore/` submodule.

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
