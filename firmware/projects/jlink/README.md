<!--
File: README.md
Function: Document combined J-Link programming for YiECG.
Author: Don
Date: 2026-07-28
Version: 1.0.0
-->

# YiECG J-Link programming

Build `firmware/projects/keil/MCUboot.uvprojx` and
`firmware/projects/keil/ECG.uvprojx` first. Run the following command from the
repository root:

```powershell
& 'C:\Program Files\SEGGER\JLink\JLink.exe' `
  -CommanderScript firmware/projects/jlink/flash-yiecg.jlink
```

The script programs:

| Image | Artifact | Address |
| --- | --- | ---: |
| Bootloader | `firmware/projects/keil/MCUboot/MCUboot.hex` | `0x08000000` |
| Confirmed application | `firmware/projects/keil/ECG/ECG.factory.bin` | `0x0800C000` |

`ECG.factory.bin` occupies exactly the 96 KiB primary slot and includes the
MCUboot header, SHA-256 TLV, trailer, and confirmed marker. Do not substitute
the raw `ECG.hex`, whose first byte is the vector table at `0x0800C200`.
