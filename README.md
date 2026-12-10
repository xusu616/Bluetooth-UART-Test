# STM32 蓝牙串口测试

基于 STM32 HAL 的蓝牙 UART 透传测试工程，使用 STM32CubeMX、CMake、Ninja 和 arm-none-eabi-gcc。

USART3 使用 PB10/TX、PB11/RX，波特率 9600、8N1；USART2 使用 PA2/TX 输出 115200、8N1 调试日志。蓝牙模块与 STM32 的收发引脚交叉连接，并共地。

收到的文字通过蓝牙回传，格式为 `[STM32] 收到的文字`。接收使用中断和 256 字节队列，主循环整理文字并发送回复。

```bash
cmake --preset Debug
cmake --build --preset Debug
st-flash --reset write build/Debug/Bluetooth-UART-Test.bin 0x08000000
```

链接脚本使用 32KB Flash、10KB RAM，初始栈顶为 `0x20002800`。修改链接脚本后会自动重新链接。

PA8 配置为推挽输出，初始化后拉高，用于检查程序运行。
