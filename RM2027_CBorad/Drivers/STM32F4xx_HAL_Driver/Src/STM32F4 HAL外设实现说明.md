# STM32F4 HAL 外设实现说明

本目录实现 HAL/LL 外设接口。工程按需编译 CAN、DMA、GPIO、RCC、SPI、TIM、UART 等源文件，外设配置参数由 `Core/Src` 的 CubeMX 初始化函数提供。

调试时先核对句柄、时钟、GPIO 复用、IRQ 和 DMA 配置。不要直接修改供应商驱动实现来调整应用行为。
