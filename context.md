<!--
File: context.md
Function: Provide compact handoff context for the standalone YiECG product.
Author: Don
Date: 2026-07-29
Version: 1.7.0
-->

# YiECG Context

## Repository

- Local path: `D:\code\mcu\YiECG`
- Product repository: `Don-207/YiECG`
- Shared framework: `YiCore/` Git submodule
- Pinned YiCore commit: `a0f21d1`
- External ST module repository: `Don-207/YiHAL-ST`
- Pinned YiHAL-ST commit: `321117a`
- Workspace manifest: `yi-manifest.yml`
- Generated module checkout: `modules/hal/st/` (ignored by product Git)
- Unified command entry: `yi.cmd`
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
- Firmware upgrade host application: `D:\code\qt\FirmwareUpgrade`
  (separate local directory, currently not a Git repository)

## Workspace and SDK

- YiCore follows a Zephyr-style application/workspace layout with board
  selection, platform adapters, manifests, thin applications, and a unified
  `yi` command.
- New independent products are created from their own repository root:
  initialize Git, add `YiCore/` as a submodule, then run
  `.\YiCore\yi.cmd board create <board> --from-board <reference>`,
  `.\YiCore\yi.cmd product create --board <board>`, and optionally
  `.\YiCore\yi.cmd image add bootloader|test`.
- Product boards are generated below the product repository's `boards/`
  directory and reference shared SoC DeviceTree files through `YiCore/dts/`.
- The legacy `create-app.cmd`, `create-board.cmd`, `create-product.cmd`,
  `create-boot.cmd`, and `create-test.cmd` commands no longer exist. The
  underlying Python creators are import-only implementation modules; all
  command-line creation goes through `yi`.
- Initialize an existing product checkout with
  `git submodule update --init --recursive`, then `.\yi.cmd update`.
- `yi update` materializes repositories pinned by `yi-manifest.yml`;
  `yi manifest freeze` writes full checked-out SHAs to
  `yi-manifest.lock.yml`.
- YiECG GCC and Keil projects both obtain STM32F1 CMSIS, Device, HAL, and LL
  files from `modules/hal/st`, not from product-local SDK copies.
- YiHAL-ST preserves upstream ST sources and licenses. YiCore-owned drivers,
  SoC adaptations, boards, and applications remain outside the SDK repository.
- The architecture reserves vendor/SoC/platform boundaries for future
  Gigadevice, HPMicro, and other MCU families.
- ARM GCC location:
  `C:\Program Files (x86)\Arm\GNU Toolchain mingw-w64-i686-arm-none-eabi\bin`.
- Qt host builds use `C:\Qt\Tools\mingw1310_64\bin`; this directory and the
  matching Qt runtime `bin` directory must be on `PATH` when invoking Ninja.

## HPMicro SDK integration

- HPM5301 will be integrated by following Zephyr-style separation:
  application -> YiCore public API -> HPM5300 SoC backend -> official HPM SDK
  -> hardware.
- Naming is reserved as vendor `hpmicro`, series/family `hpm5300`, model
  `hpm5301`, platform ID `hpmicro-hpm5300`, and architecture `riscv`.
- The private `Don-207/YiHAL-HPMicro` repository has been created at
  `D:\code\mcu\YiHAL-HPMicro`; its initial commit is `5d8e488`.
- YiHAL-HPMicro keeps the official
  `https://github.com/hpmicro/hpm_sdk.git` repository as an unmodified shallow
  submodule pinned to `88b01b43900d8c30844a1e5cdd3f3b7aff6db40e`.
- The HPM SDK submodule is initialized locally at the pinned commit. The
  official `hpm5301evklite` target identifies `HPM5301`, J-Link device
  `HPM5301xEGx`, and 1 MiB on-board QSPI NOR flash.
- Vendor SDK files belong in the external YiHAL module. YiCore owns RISC-V
  architecture support, the HPM5300 SoC backend, DeviceTree descriptions,
  bindings, platform CMake adapter, linker integration, and common driver
  adaptation. A product repository owns the concrete HPM5301 board wiring,
  clocks, pin assignments, and enabled devices.
- YiCore reserves `arch/riscv/`, `soc/hpmicro/hpm5300/`, and
  `dts/riscv/hpmicro/hpm5301/`. Platform `hpmicro-hpm5300` and its external
  HPM SDK package are registered as reserved/pending; no build adapter is
  advertised yet.
- Bring-up order is startup/linker and trap handling, system clock/timebase,
  polling UART console, GPIO/pinmux/clock, timer/flash, then SPI/I2C and
  advanced interrupt/DMA peripherals. RISC-V ISA/ABI flags must be taken from
  an official HPM5301 SDK example rather than inferred from a nearby model.
- YiHAL-HPMicro is registered as an optional product workspace module. The
  YiCore working tree now contains vendor-neutral RV32 machine-mode interrupt
  lock/restore and fence primitives plus
  `applications/hpm5301-bringup/`. The minimum target reuses the official
  HPM5301EVKLite startup, trap, clock, UART0, boot header, and Flash XIP linker
  path. The primary toolchain is HPM's GCC 13.2 at
  `D:\toolchains\rv32imac_zicsr_zifencei_multilib_b_ext-win`; the SDK
  automatically extends the `rv32imac_zicsr_zifencei` baseline with
  `zba/zbb/zbc/zbs`, using ABI `ilp32`. xPack GCC 12.4.0-2 remains a
  compatibility build without B extensions. Hardware validation is still
  required before the platform and SDK package states can change to ready.
- Unified product creation now recognizes model `hpm5301` and reference board
  `hpm5301evklite`. `yi board create`, `yi product create`, and `yi update`
  generate the official-SDK CMake application, pin YiHAL-HPMicro, and
  recursively initialize its nested HPM SDK submodule. The first generated
  version deliberately reuses the SDK's EVK board backend; a custom PCB needs
  its own SDK board backend before its clocks or pin wiring diverge.
- An interrupted SDK download backup remains outside Git at
  `D:\code\mcu\YiHAL-HPMicro-partial-backup` and can be removed after confirming
  it is no longer needed.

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
- Before `0xFD` succeeds, received bytes go only to the normal ECG parser.
  After it succeeds, received bytes go only to the upgrade parser, so the
  shared `AA 55` header is unambiguous.
- Upgrade frame: `AA 55 | version | command | sequence | reserved |
  payload-length-LE16 | payload | CRC16-LE`; version is `0x01`, reserved is
  zero, maximum payload is 260 bytes, and responses set command bit `0x80`.
- Upgrade commands: query `0x01`, begin/resume `0x10`, sequential write
  `0x11`, finish `0x12`, status `0x13`, and reboot `0x14`.
- WRITE carries a little-endian 32-bit offset followed by at most 256 image
  bytes. Completed flash pages are checkpointed for resume after reset.
- The transmitted `yiecg-application.upgrade.bin` contains a 64-byte product
  package header followed by the MCUboot-formatted image. Hardware ID is `1`.
- Upgrade policy and persistence are reusable YiCore modules under
  `YiCore/subsys/boot/mcuboot/`; the product UART adapter remains in
  `firmware/images/application/App/`.
- This product intentionally uses no signing key. MCUboot checks SHA-256
  integrity but does not authenticate the firmware producer.

## Firmware identity and host conversion

- `yi_build_info_t` format version is `2` and its serialized size is 96 bytes.
- The record retains image, semantic version, build date, and build time, and
  now embeds `project_name = "YiECG"` and `project_id = 1`.
- GCC and Keil invoke `yi_build_info_gen.py` with `--project-name YiECG` and
  `--project-id 1`; the record remains present after HEX-to-MCUboot-BIN
  conversion.
- Project identity and hardware compatibility have distinct roles:
  `project_name/project_id` live inside APP build metadata, while
  `hardware_id = 1` lives in the 64-byte `upgrade.bin` package header.
- The Qt `FirmwareUpgrade` tool has a firmware-conversion page that validates
  Intel HEX records, extracts the APP from `0x0800C200`, generates a 512-byte
  MCUboot header, appends the SHA-256 TLV, and names output with the firmware
  version, for example `yiecg-application_v1.0.0.mcuboot.bin`.
- The conversion and MCU pages display project identity, firmware and MCUboot
  versions, build date/time, APP/BIN sizes, slot usage, initial stack pointer,
  reset handler, SHA-256, and digest status.
- The host accepts only project `YiECG` with project ID `1`; mismatches are
  rejected before upgrade. The device independently compares the upgrade
  package `hardware_id` with `ECG_UPDATE_HARDWARE_ID` and rejects a mismatch.
- Detailed host conversion documentation is stored at
  `D:\code\qt\FirmwareUpgrade\HEX_TO_MCUBOOT_BIN.md`.

## Validation

- YiCore `main` at `fe38fb5` is clean, matches `origin/main`, and passed all
  101 Python unit tests.
- YiCore commit `a0f21d1` contains the HPM5301 architecture and product-creation
  additions and passes all 107 Python tests. A generated temporary HPM5301
  product also completed
  an official-toolchain CMake/Ninja build. The direct bring-up release Flash
  XIP build produced an ELF with
  entry `0x80003000`, text 40,608 bytes, data 472 bytes, bss 8,232 bytes, and
  a 52,184-byte BIN. BIN SHA-256 is
  `4086AD727E19D2546D12A06835DC64BC4BD843AEDB18AA8761CE68F2799D7C80`.
- YiECG commits `8538766` (serial upgrade protocol) and `5e7d158` (YiCore
  submodule plus context update) were pushed to `origin/main`.
- YiHAL-HPMicro `main` is clean and pushed; GitHub reports the HPM SDK entry as
  a submodule at the expected pinned SHA.

- Keil application with update service: Code 43,080; RO 1,520; RW 468;
  ZI 5,012 bytes; 0 errors and 0 warnings.
- Keil MCUboot: Code 39,914; RO 1,310; RW 240; ZI 5,800 bytes;
  0 errors and 0 warnings.
- GCC application with explicit upgrade mode: text 24,816; data 484;
  bss 5,952 bytes.
- GCC MCUboot without keys/Newlib/heap: text 20,336; data 236;
  bss 5,800 bytes.
- MCUboot-formatted application verification and upgrade package generation:
  passed.
- Build-info generator unit tests passed for format v2 and project identity.
- Rebuilt MCUboot BIN contains `application`, version `1.0.0`, project
  `YiECG`, project ID `1`, and a valid SHA-256 TLV; size is 25,872 bytes.
- Qt 6.11.1/MSVC 2022 FirmwareUpgrade debug build passed with project-aware
  HEX/BIN parsing and mismatch rejection.
- GCC board test: text 24,868; data 236; bss 3,280 bytes.
- Qt ECGMonitor build and protocol test, including `0xFD` command generation:
  passed.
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

