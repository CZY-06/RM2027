# CMSIS-RTOS V2 适配接口说明

本目录提供 CMSIS-RTOS V2 API 到 FreeRTOS 内核的适配实现与头文件。工程的 CubeMX FreeRTOS 任务入口通过此适配层调用内核。

任务创建、延时、队列等函数参数含义见 `cmsis_os2.h`。堆栈、优先级和 RTOS 对象由 CubeIDE 生成配置管理。
