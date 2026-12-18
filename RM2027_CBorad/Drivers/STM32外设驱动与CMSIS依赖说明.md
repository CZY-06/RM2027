# STM32 外设驱动与 CMSIS 依赖说明

本目录保存 ST 提供的 STM32F4 HAL、CMSIS-Core 和 STM32F4 器件定义。应用通过 HAL 初始化 CAN、DMA、GPIO、SPI、TIM、UART 等外设，并使用 CMSIS 提供的 Cortex-M4 寄存器与启动支持。

子目录分别提供 HAL 头文件/实现和 CMSIS 通用/芯片专用接口。函数签名、参数单位和宏定义以各头文件及 ST 对应版本手册为准。项目硬件参数在 `Core/Src` 初始化或 CubeIDE `.ioc` 中配置，不在第三方驱动里改 PID 或机构参数。
