# STM32F4 HAL 外设接口说明

本目录提供 HAL/LL 外设函数声明和初始化结构体，覆盖 CAN、DMA、GPIO、RCC、SPI、TIM、UART 等本工程使用模块。

接口参数与状态返回见对应 `stm32f4xx_hal_*.h`。硬件配置应改 CubeMX 生成配置，应用层通过 `Core/Inc` 声明的句柄调用。
