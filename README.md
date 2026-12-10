# STM32 蓝牙串口测试

基于 STM32 HAL 的蓝牙 UART 透传测试工程，使用 STM32CubeMX、CMake、Ninja 和 arm-none-eabi-gcc。

## 功能

- 接收蓝牙模块通过 USART3 发来的串口数据。
- 收到字符 `1`：PA8 输出高电平；收到字符 `0`：PA8 输出低电平。
- PA8 上电默认低电平，控制命令不需要换行。
- 文字通过蓝牙回传，格式为 `[STM32] 收到的文字`。
- USART2 输出启动信息、收到的数据和收发统计。

## 接线

| 功能 | STM32 引脚 | 接线 |
| --- | --- | --- |
| 蓝牙发送 | PB10 / USART3_TX | 接蓝牙模块 RXD |
| 蓝牙接收 | PB11 / USART3_RX | 接蓝牙模块 TXD |
| 调试日志 | PA2 / USART2_TX | 接 USB-TTL RXD |
| 预留串口输入 | PA3 / USART2_RX | 当前程序不读取 |
| LED 控制 | PA8 | 经限流电阻接 LED 正极，LED 负极接 GND |
| SWD 数据 | PA13 | 接 ST-Link SWDIO |
| SWD 时钟 | PA14 | 接 ST-Link SWCLK |
| 公共地 | GND | STM32、蓝牙模块及调试器共地 |

当前使用 BK3432 蓝牙底板，供电按底板丝印 **3.6–6V**，VCC 接稳压 5V，TXD/RXD 使用 3.3V 电平。模块 RXD/TXD 与 STM32 交叉连接。

- 蓝牙串口 USART3：**9600、8N1、无流控**，模块 UART 波特率需一致。
- 调试串口 USART2：**115200、8N1、无流控**。
- 系统时钟：内部 HSI **8MHz**。
- 链接脚本：**32KB Flash、10KB RAM**，初始栈顶 `0x20002800`。

## 编译和烧录

安装 CMake、Ninja、arm-none-eabi-gcc 和 stlink 工具后，在工程目录执行：

```bash
cmake --preset Debug
cmake --build --preset Debug
```

输出文件位于 `build/Debug/`：

- `Bluetooth-UART-Test.elf`
- `Bluetooth-UART-Test.bin`
- `Bluetooth-UART-Test.hex`

删除 `build/Debug/` 后重新执行上述两条命令即可恢复。

烧录：

```bash
st-flash --reset write build/Debug/Bluetooth-UART-Test.bin 0x08000000
```

使用 VSCode Cortex-Debug 时，选择 `Bluetooth-UART-Test (ST-Link)` 后按 F5。调试器自动编译并下载，在 `main` 暂停；继续运行后执行初始化和主循环。

## 手机测试

1. 按模块固件选择 BLE 或经典蓝牙 SPP 连接。
2. 选择文本发送：`1` 亮灯，`0` 灭灯，不需要换行。十六进制模式分别发送 `31`、`30`。
3. 发送 `hello`，回显为 `[STM32] hello`。文字带 CR/LF 时立即回传，不带换行时在输入空闲约 200ms 后回传。
4. 使用 BLE 时，向透传服务的可写特征发送数据，并订阅返回特征的 Notify/Indicate 通知。

控制命令按每个接收字节处理，连续发送 `10` 会依次拉高、拉低 PA8，最终保持低电平。其他字符保持 PA8 原电平。

## 代码结构

- `App/bluetooth_test.c/.h`：接收队列、PA8 命令处理、文字回显和统计。
- `Core/Src/main.c`：PA8 初始化、外设初始化和主循环。
- `Bluetooth-UART-Test.ioc`：CubeMX 工程配置。
- `STM32F103xx_FLASH.ld`：Flash、RAM 和栈布局。
- `.vscode/`：编译任务和 ST-Link 调试配置。

USART3 使用中断接收，每次接收一个字节并放入 256 字节队列；主循环处理命令、整理文字并发送回复。USART2 每两秒输出 `[STAT]` 统计，调试器也可查看 `bluetooth_test_stats`。
