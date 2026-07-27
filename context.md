<!--
File: context.md
Function: Provide compact handoff context for the standalone YiECG product.
Author: Don
Date: 2026-07-27
Version: 1.0.0
-->

# YiECG Context

## Repository

- Local path: `D:\code\mcu\YiECG`
- Product repository: `Don-207/YiECG`
- Shared framework: `YiCore/` Git submodule
- Pinned YiCore commit: `14d5b89d58648a78cca9bda59963f3dff0bfe221`
- MCU: STM32F103RCT6
- Board: `boards/ECG-Board/`
- Firmware root: `firmware/`
- Production image: `firmware/images/application/`
- Bootloader scaffold: `firmware/images/bootloader/`
- Board-test image: `firmware/images/test/`
- Keil application project: `firmware/projects/keil/application/ECG.uvprojx`
- GCC entry: `firmware/projects/gcc/CMakeLists.txt`
- Host application: `Tools/ECGMonitor/`

## Protocol

- USART1: 115200, 8N1, no flow control.
- Header: `AA 55`.
- Message head: host command `0x04`, ECG response `0x84`.
- CRC: CRC-16/MODBUS, little-endian.
- Heartbeat: `0x00`.
- ECG control: `0x01`; value `0x00` stops upload and `0x01` starts upload.
- ECG data response: `0x02`, complete frame length 16 bytes.
- Version query/response: `0xFF`, complete response length 44 bytes.
- ECG upload is disabled after reset and starts only after the control command.

## Validation

- Keil application: 0 errors, 0 warnings.
- Keil application: Code 36,010; RO 1,474; RW 468; ZI 3,220 bytes.
- GCC application: text 37,612; data 476; bss 3,752 bytes.
- GCC bootloader scaffold: text 24,092; data 236; bss 3,256 bytes.
- GCC board test: text 24,868; data 236; bss 3,280 bytes.
- Qt protocol test: passed.
- ECG simulator: COM6, 60 BPM, five leads connected.

## New-session prompt

> Read `context.md`, run `git status -sb`, and continue from the current files.
> Do not modify the YiCore submodule unless the task explicitly requires a
> framework upgrade.

## Rules

- Product-only code stays in this repository.
- Shared MCU/HAL code stays once under `firmware/common/`; each image contains
  only its own entry, DTS, version, and image-specific logic.
- All three GCC images currently link as standalone images at `0x08000000`.
  Do not relocate the application until the flash partition and boot policy
  have been reviewed.
- Shared framework changes go to YiCore and enter YiECG only by updating the
  tested submodule commit.
- New files include function, author Don, date, and version headers.
- New functions and variables require meaningful comments.
