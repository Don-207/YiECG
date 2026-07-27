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
- Pinned YiCore commit: `52a970e3d1d6fa7b1b34bab331d33c8d501603c9`
- MCU: STM32F103RCT6
- Board: `boards/ECG-Board/`
- Firmware: `applications/ECG/`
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

- Keil firmware: 0 errors, 0 warnings.
- Flash: 37,732 bytes.
- RAM: 3,688 bytes.
- Qt protocol test: passed.
- ECG simulator: COM6, 60 BPM, five leads connected.

## New-session prompt

> Read `context.md`, run `git status -sb`, and continue from the current files.
> Do not modify the YiCore submodule unless the task explicitly requires a
> framework upgrade.

## Rules

- Product-only code stays in this repository.
- Shared framework changes go to YiCore and enter YiECG only by updating the
  tested submodule commit.
- New files include function, author Don, date, and version headers.
- New functions and variables require meaningful comments.
