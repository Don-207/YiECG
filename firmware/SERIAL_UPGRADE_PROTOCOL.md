<!--
File: SERIAL_UPGRADE_PROTOCOL.md
Function: Define the YiECG UART firmware-upgrade protocol and host workflow.
Author: Don
Date: 2026-07-29
Version: 1.0.0
-->

# YiECG 串口固件升级协议

## 1. 适用范围

本文定义 YiECG STM32F103RCT6 应用程序通过 USART1 接收 MCUboot 升级包的协议。

升级系统由三层组成：

1. ECG 常规协议：发送 `0xFD` 命令进入独占升级模式。
2. UART 升级协议：查询、开始、分片写入、完成、状态查询和重启。
3. MCUboot 升级包：64 字节产品包头加 MCUboot 格式镜像。

串口参数：

| 参数 | 值 |
|---|---|
| 串口 | USART1 |
| 波特率 | 115200 |
| 数据位 | 8 |
| 停止位 | 1 |
| 校验位 | 无 |
| 流控 | 无 |
| 多字节整数 | 小端序 |
| CRC | CRC-16/MODBUS，多项式 `0xA001`，初值 `0xFFFF` |

## 2. 升级文件

串口传输使用 `*.upgrade.bin`，不能直接发送 HEX、原始 APP BIN 或裸 MCUboot BIN。

文件结构：

```text
+------------------------------+ 文件偏移 0
| 64 字节产品升级包头          |
+------------------------------+ 文件偏移 64
| MCUboot 格式 APP 镜像        |
| Header + APP + SHA-256 TLV   |
+------------------------------+
```

当前产品参数：

| 参数 | 值 |
|---|---:|
| Hardware ID | `1` |
| Firmware Type | `2`，Application |
| MCUboot Header Size | `0x200` |
| MCUboot Slot Size | `0x18000` |
| 单次最大镜像数据 | 256 字节 |
| Flash 写入对齐 | 2 字节 |

## 3. 进入升级模式

设备复位后默认运行 ECG 常规协议。上位机必须先发送常规 ECG 命令 `0xFD`，设备接受后才会把 USART1 接收数据交给升级协议解析器。

### 3.1 请求帧

常规 ECG 请求固定为 12 字节：

| 偏移 | 长度 | 字段 | 值 |
|---:|---:|---|---|
| 0 | 2 | SOF | `AA 55` |
| 2 | 2 | 总长度 | `0C 00` |
| 4 | 1 | Slave ID | `04` |
| 5 | 1 | Message Index | 上位机递增 |
| 6 | 1 | Command | `FD` |
| 7 | 3 | 授权标记 | `11 22 33` |
| 10 | 2 | CRC16 | 覆盖偏移 0～9，小端 |

Message Index 为 `0x01` 时，完整示例：

```text
AA 55 0C 00 04 01 FD 11 22 33 90 FB
```

### 3.2 响应帧

设备使用 ECG 响应头 `0x84`，并回显 Message Index。

成功数据：

```text
FD 00 00 00
```

授权标记错误时：

```text
FD FF FF FF
```

设备只有在成功响应已经发出后才进入升级模式。

### 3.3 模式切换行为

进入升级模式后：

- 停止主动上传 ECG 数据；
- USART1 后续字节只进入升级协议解析器；
- 常规心跳、控制、版本查询不再解析；
- 正常 ECG 协议只会在设备复位后恢复。

## 4. UART 升级帧

### 4.1 请求格式

```text
AA 55 | Version | Command | Sequence | Reserved |
PayloadLength_LE16 | Payload | CRC16_LE
```

| 偏移 | 长度 | 字段 | 说明 |
|---:|---:|---|---|
| 0 | 2 | SOF | 固定 `AA 55` |
| 2 | 1 | Version | 固定 `01` |
| 3 | 1 | Command | 请求命令 |
| 4 | 1 | Sequence | 上位机请求序号 |
| 5 | 1 | Reserved | 必须为 `00` |
| 6 | 2 | Payload Length | 0～260，小端 |
| 8 | N | Payload | 命令数据 |
| 8+N | 2 | CRC16 | 覆盖 Version 至 Payload，不包含 SOF |

请求总长度：

```text
10 + Payload Length
```

无负载的 QUERY_INFO 请求示例，Sequence 为 `0x02`：

```text
AA 55 01 01 02 00 00 00 3D B2
```

### 4.2 响应格式

响应 Command 等于请求 Command 按位或 `0x80`：

```text
Response Command = Request Command | 0x80
```

响应负载固定以前两个字节开头：

```text
Status | Reserved(00) | Response Data
```

完整响应：

```text
AA 55 | 01 | Command|80 | Sequence | 00 |
PayloadLength_LE16 | Status | 00 | Data | CRC16_LE
```

Sequence 必须回显请求值。上位机应使用它关联请求和响应。

## 5. 命令定义

| 命令 | 名称 | 请求负载长度 | 说明 |
|---:|---|---:|---|
| `0x01` | QUERY_INFO | 0 | 查询设备和升级能力 |
| `0x10` | BEGIN | 64 | 开始或恢复升级 |
| `0x11` | WRITE | 6～260 | 顺序写入镜像数据 |
| `0x12` | FINISH | 0 | 校验完整镜像并请求测试交换 |
| `0x13` | QUERY_STATUS | 0 | 查询会话状态和已接收偏移 |
| `0x14` | REBOOT | 0 | FINISH 成功后复位 |

## 6. QUERY_INFO（0x01）

请求无负载。

成功响应 Data 长度为 17 字节：

| Data 偏移 | 长度 | 字段 | 当前值/说明 |
|---:|---:|---|---|
| 0 | 2 | Hardware ID | 当前为 `1` |
| 2 | 2 | Max Chunk | 当前为 `256` |
| 4 | 2 | Current Major | 当前运行版本 |
| 6 | 2 | Current Minor | 当前运行版本 |
| 8 | 2 | Current Patch | 当前运行版本 |
| 10 | 2 | Current Build | 当前运行版本 |
| 12 | 4 | Max Image Size | Secondary Slot 减 Trailer |
| 16 | 1 | Active | `0` 空闲，`1` 正在接收 |

上位机应在 BEGIN 前检查：

- Hardware ID 与升级包头一致；
- 待升级镜像不超过 Max Image Size；
- 分片长度不超过 Max Chunk。

## 7. BEGIN（0x10）

请求负载必须是 `upgrade.bin` 的前 64 字节，即完整产品升级包头。

成功响应 Data：

| 偏移 | 长度 | 字段 |
|---:|---:|---|
| 0 | 4 | Resume Offset |

Resume Offset 是 MCUboot 镜像负载内的相对偏移，不包含 64 字节产品包头。

上位机收到成功响应后，应从文件偏移：

```text
payload_offset + resume_offset
```

继续读取并发送。其中 `payload_offset` 当前为 64。

BEGIN 会检查：

- 包头 Magic、版本、大小和 CRC；
- Hardware ID；
- Firmware Type；
- Reserved 和 Flags；
- 版本降级策略；
- 镜像大小、Slot 容量和写入对齐；
- 是否存在相同升级包的断点记录。

## 8. WRITE（0x11）

请求负载：

```text
Offset_LE32 | Image Data
```

| 字段 | 长度 | 说明 |
|---|---:|---|
| Offset | 4 | MCUboot 镜像内相对偏移 |
| Image Data | 2～256 | 必须为偶数字节 |

负载总长度必须为 6～260 字节。

设备只接受严格顺序写入：

```text
Offset == 当前 received_offset
```

成功或失败响应 Data 均包含：

| 偏移 | 长度 | 字段 |
|---:|---:|---|
| 0 | 4 | Received Offset |

推荐每次发送 256 字节。最后一包仍需满足 2 字节写入对齐；当前构建链生成的 MCUboot 镜像已按 2 字节对齐。

上位机应等待每个 WRITE 响应后再发送下一包，不应并发发送。

## 9. QUERY_STATUS（0x13）

请求无负载。

成功响应 Data 长度为 8 字节：

| 偏移 | 长度 | 字段 |
|---:|---:|---|
| 0 | 1 | Active |
| 1 | 3 | Reserved，当前为 0 |
| 4 | 4 | Received Offset |

该命令可用于界面刷新和异常恢复，但正式恢复流程仍应重新发送 BEGIN，让设备根据持久化记录返回可靠 Resume Offset。

## 10. FINISH（0x12）

请求无负载。

设备执行：

1. 检查是否已接收完整 MCUboot 镜像；
2. 比较升级包版本与 MCUboot Header 版本；
3. 校验整个 MCUboot 镜像 CRC-16/MODBUS；
4. 校验 MCUboot Header、镜像结构和 SHA-256 TLV；
5. 写入 MCUboot test-swap 标志；
6. 清除断点状态分区；
7. 允许 REBOOT。

只有 FINISH 返回状态 `0` 后，REBOOT 才会被接受。

## 11. REBOOT（0x14）

请求无负载。

前置条件：当前运行周期内 FINISH 已成功。

设备先发送成功响应，等待约 50 ms，然后执行系统复位。复位后 MCUboot 将新镜像从 Secondary Slot 交换到 Primary Slot，并以测试状态启动。

新 APP 持续健康运行约 5 秒且 UART DMA 无异常后确认镜像。若未确认，MCUboot 会在后续复位时回滚旧镜像。

## 12. 状态码

### 12.1 升级模块状态

| 状态 | 名称 | 含义 |
|---:|---|---|
| `0x00` | OK | 命令成功 |
| `0x01` | BAD_ARGUMENT | 内部参数错误 |
| `0x02` | BAD_HEADER | 升级包头格式或头 CRC 错误 |
| `0x03` | HW_MISMATCH | Hardware ID 不匹配 |
| `0x04` | SIZE_ERROR | 镜像大小或写入对齐错误 |
| `0x05` | VERSION_REJECTED | 待升级版本低于当前版本 |
| `0x06` | STATE_ERROR | 升级状态或命令顺序错误 |
| `0x07` | FLASH_ERROR | Flash 擦写失败 |
| `0x08` | OFFSET_ERROR | WRITE 偏移不是期望值 |
| `0x09` | CRC_ERROR | 完整镜像 CRC 错误 |
| `0x0A` | IMAGE_ERROR | MCUboot 镜像或版本不合法 |
| `0x0B` | RECORD_ERROR | 断点记录写入失败 |

### 12.2 UART 协议状态

| 状态 | 名称 | 含义 |
|---:|---|---|
| `0xE0` | FRAME_ERROR | 版本、Reserved、长度或命令负载错误 |
| `0xE1` | CRC_ERROR | 当前 UART 帧 CRC 错误 |
| `0xE2` | UNSUPPORTED | 不支持的命令 |

## 13. 64 字节升级包头

所有字段均为小端序。

| 偏移 | 长度 | 字段 | 当前要求 |
|---:|---:|---|---|
| 0 | 4 | Magic | `0x55504744` |
| 4 | 2 | Header Version | `1` |
| 6 | 2 | Header Size | `64` |
| 8 | 2 | Hardware ID | YiECG 为 `1` |
| 10 | 1 | Firmware Type | Application 为 `2` |
| 11 | 1 | Reserved0 | `0` |
| 12 | 4 | Payload Offset | 当前为 `64` |
| 16 | 4 | Image Size | MCUboot 镜像长度 |
| 20 | 4 | Image CRC | 低 16 位为 CRC-16/MODBUS |
| 24 | 2 | Version Major | 版本号 |
| 26 | 2 | Version Minor | 版本号 |
| 28 | 2 | Version Patch | 版本号 |
| 30 | 2 | Version Build | 版本号 |
| 32 | 12 | Build Date | NUL 填充 ASCII |
| 44 | 9 | Build Time | NUL 填充 ASCII |
| 53 | 3 | Reserved1 | 全部为 `0` |
| 56 | 4 | Flags | 当前为 `0` |
| 60 | 4 | Header CRC | 低 16 位为偏移 0～59 的 CRC-16/MODBUS |

注意：

- `project_name/project_id` 位于 MCUboot 镜像内部的 `yi_build_info` v2；
- `hardware_id` 位于本升级包头；
- 上位机可提前校验工程身份，设备端最终强制校验 Hardware ID。

## 14. CRC-16/MODBUS

参考实现：

```c
uint16_t crc16_modbus(const uint8_t *data, uint32_t length)
{
    uint16_t crc = 0xFFFF;
    while (length-- != 0) {
        crc ^= *data++;
        for (uint8_t bit = 0; bit < 8; ++bit) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
        }
    }
    return crc;
}
```

UART 升级帧的 CRC 范围：

```text
Version、Command、Sequence、Reserved、Payload Length、Payload
```

不包含 `AA 55`，CRC 低字节先发送。

## 15. 推荐升级时序

```text
Host                                      Device
 |                                          |
 |-- ECG 0xFD + 11 22 33 ----------------->|
 |<--------------- ECG 0xFD + 00 00 00 ----|
 |                                          | 进入独占升级模式
 |-- QUERY_INFO --------------------------->|
 |<--------------- 设备信息 ----------------|
 |                                          |
 |-- BEGIN(package header, 64 bytes) ------>|
 |<--------------- resume_offset -----------|
 |                                          |
 |-- WRITE(offset, <=256 bytes) ----------->|
 |<--------------- received_offset ---------|
 |                  ...                     |
 |-- WRITE(last block) -------------------->|
 |<--------------- image_size --------------|
 |                                          |
 |-- FINISH ------------------------------->|
 |<--------------- OK ----------------------|
 |                                          |
 |-- REBOOT ------------------------------->|
 |<--------------- OK ----------------------|
 |                                          | Reset
 |                                          | MCUboot test swap
 |                                          | APP health confirm
```

## 16. 超时、重试和恢复建议

- 普通查询超时建议 500 ms。
- WRITE 涉及 Flash 写入，超时建议至少 1 s。
- BEGIN 首次执行可能擦除 Secondary Slot，建议允许更长超时。
- 每条命令保持相同 Sequence 重试，收到匹配响应后再递增。
- WRITE 超时时先发 QUERY_STATUS 或重新 BEGIN，不应盲目跳过数据。
- 设备只在 Flash 页边界和完整镜像位置持久化断点。
- 断电重连后重新执行：进入升级模式、QUERY_INFO、BEGIN。
- BEGIN 返回的 Resume Offset 是唯一可靠的续传起点。
- 如果 BEGIN 返回 0，上位机必须从 MCUboot 镜像首字节重新发送。

## 17. 实现位置

| 文件 | 职责 |
|---|---|
| `firmware/images/application/App/ecg_protocol.c` | `0xFD` 进入升级模式的常规协议响应 |
| `firmware/images/application/App/ecg_service.c` | UART 路由和独占升级模式 |
| `firmware/images/application/App/ecg_update_service.c` | 升级帧解析、命令分发和响应 |
| `YiCore/subsys/boot/mcuboot/yi_mcuboot_update.c` | 包头策略、断点、版本和完整性校验 |
| `YiCore/subsys/boot/mcuboot/yi_mcuboot_upgrade.c` | Secondary Slot 写入和 MCUboot 操作 |
| `YiCore/scripts/yi_mcuboot_package.py` | 生成 64 字节升级包头 |

