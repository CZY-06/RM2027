# STM32F4 HAL 驱动说明

本目录包含 ST STM32F4 HAL 源码、接口头文件和 Legacy 兼容定义。当前工程启用的模块由 `stm32f4xx_hal_conf.h` 控制，项目初始化代码位于 `Core/Src/`。

各 `HAL_*` 函数的句柄、初始化结构体字段和返回值见对应头文件。引脚、波特率、定时周期和 DMA 配置应在 CubeIDE/.ioc 修改后生成，不直接改 HAL 库。
