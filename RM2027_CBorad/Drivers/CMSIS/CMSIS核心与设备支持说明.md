# CMSIS 核心与设备支持说明

本目录为 ARM CMSIS 与 ST STM32F4 器件支持依赖，包含 CMSIS-Core 通用头文件及 STM32F4 器件定义、启动模板。常用内容位于 `Include/` 和 `Device/ST/STM32F4xx/`。

接口面向芯片寄存器和编译器适配。工程选用的芯片宏为 `STM32F407xx`，切换具体器件时核对器件头文件和启动向量。此目录没有应用层调参项。
