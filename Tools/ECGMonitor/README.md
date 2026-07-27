# ECG 5 导联上位机

Qt Widgets 串口监护工具。接收固件上传的 I、II、V 三路原始值，在 PC 端计算
III、aVR、aVL、aVF 和 BPM，实时显示 7 路波形、导联脱落及通信统计，并可记录 CSV。

## 构建

依赖 Qt 5.15+ 或 Qt 6（Widgets、SerialPort）和 CMake：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:\Qt\6.11.1\mingw_64 `
  -DCMAKE_C_COMPILER=C:\Qt\Tools\mingw1310_64\bin\gcc.exe `
  -DCMAKE_CXX_COMPILER=C:\Qt\Tools\mingw1310_64\bin\g++.exe
cmake --build build
ctest --test-dir build --output-on-failure
```

使用 MinGW 时将 `CMAKE_PREFIX_PATH` 改为对应 Qt kit 目录。运行 `ECGMonitor`，
选择串口后连接；通信参数固定为 115200、8N1、无流控。

## 固件协议

每帧固定 15 字节：

| 偏移 | 内容 |
|---:|---|
| 0..1 | `AA 55` |
| 2..3 | 总长度 `15`，小端 |
| 4 | `0x84`（从机响应，ECG ID 0x04） |
| 5 | 递增消息索引 |
| 6..7 | Lead I，`int16` 小端 |
| 8..9 | Lead II，`int16` 小端 |
| 10..11 | Chest V，`int16` 小端 |
| 12 | 脱落位：bit0 RA、bit1 LA、bit2 LL、bit3 V、bit4 RL |
| 13..14 | CRC-16/MODBUS，小端 |

固件 ADS1298 为 500 SPS，每 5 个样本上传一个，因此上位机采样率按 100 Hz 处理。
派生关系：`III=II-I`、`aVR=-(I+II)/2`、`aVL=I-II/2`、`aVF=II-I/2`。
BPM 是基于 II 导联的自适应 QRS 检测结果，仅供工程调试，不用于医疗诊断。
