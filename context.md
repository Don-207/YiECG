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
- Pinned YiCore commit: `6853011`
- MCU: STM32F103RCT6
- Board: `boards/ECG-Board/`
- Firmware root: `firmware/`
- Production image: `firmware/images/application/`
- Bootloader image configuration: `firmware/images/bootloader/`
- Board-test image: `firmware/images/test/`
- Keil application project: `firmware/projects/keil/ECG.uvprojx`
- Keil bootloader project: `firmware/projects/keil/MCUboot.uvprojx`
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
- Upgrade entry: `0xFD`; request data `11 22 33`, success response data
  `00 00 00`, and failure response data `FF FF FF`.
- ECG upload is disabled after reset and starts only after the control command.

## Upgrade architecture

- MCUboot uses scratch swap, not overwrite-only.
- Flash layout: boot `0x08000000+0xC000`, primary `0x0800C000+0x18000`,
  secondary `0x08024000+0x18000`, update state
  `0x0803C000+0x3000`, scratch `0x0803F000+0x1000`.
- The MCUboot-formatted application starts at `0x0800C000`; its 512-byte header
  precedes the vector table at `0x0800C200`. One erase page is reserved for
  the slot trailer.
- A downloaded image is requested as a test swap. The application confirms it
  after five seconds of healthy UART DMA operation; otherwise MCUboot rolls it
  back on the next boot.
- After a valid ECG `0xFD` command, USART1 switches exclusively to the
  `AA 55` UART upgrade protocol: query, begin, sequential write, finish,
  status, reboot, package CRC, image CRC, hardware/version policy, and
  page-level resume. Normal ECG parsing resumes only after reset.
- Upgrade policy and persistence are reusable YiCore modules under
  `YiCore/subsys/boot/mcuboot/`; the product UART adapter remains in
  `firmware/images/application/App/`.
- This product intentionally uses no signing key. MCUboot checks SHA-256
  integrity but does not authenticate the firmware producer.

## Validation

- Keil application with update service: Code 43,080; RO 1,520; RW 468;
  ZI 5,012 bytes; 0 errors and 0 warnings.
- Keil MCUboot: Code 39,914; RO 1,310; RW 240; ZI 5,800 bytes;
  0 errors and 0 warnings.
- GCC application with update service: text 24,600; data 484; bss 5,952 bytes.
- GCC MCUboot without keys/Newlib/heap: text 20,336; data 236;
  bss 5,800 bytes.
- Signed application verification and legacy package generation: passed.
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
- The application links in MCUboot primary slot 0; bootloader links at
  `0x08000000`; the board-test image remains standalone.
- Shared framework changes go to YiCore and enter YiECG only by updating the
  tested submodule commit.
- New files include function, author Don, date, and version headers.
- New functions and variables require meaningful comments.
- Keil/ARMClang is the primary firmware toolchain; GCC is retained for
  secondary validation.

