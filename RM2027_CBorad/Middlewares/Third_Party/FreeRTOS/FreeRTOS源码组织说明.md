# FreeRTOS 源码组织说明

本目录保存 CubeIDE 生成的 FreeRTOS 内核源码，包含 `Source/` 内核实现、CMSIS-RTOS V2 适配、公共头文件和 ARM Cortex-M4F 移植层。项目任务调度见 [FreeRTOS 业务任务调度接口说明](../../../Extern/FreeRTOS_Task_Manager/FreeRTOS业务任务调度接口说明.md)。

内核源码保持第三方结构。任务数量、优先级、栈大小、tick 与 heap 配置由 CubeIDE 的 `.ioc` 和 `FreeRTOSConfig.h` 管理。
