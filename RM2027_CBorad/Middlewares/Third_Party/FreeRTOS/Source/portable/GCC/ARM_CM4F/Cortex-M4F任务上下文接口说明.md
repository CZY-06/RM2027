# Cortex-M4F 任务上下文接口说明

本目录的 `port.c` 与 `portmacro.h` 实现 FreeRTOS Cortex-M4F 上下文切换、中断优先级规则和临界区接口。工程目标为 STM32F407 Cortex-M4F。

NVIC 优先级分组和最大系统调用中断优先级应与 `FreeRTOSConfig.h`、HAL 中断配置一致。错误任务切换优先先核对配置，不直接改端口实现。
