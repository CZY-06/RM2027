# FreeRTOS 堆分配实现说明

本目录提供 FreeRTOS heap 策略。本工程使用 `heap_4.c`，支持释放和合并空闲块。

总堆空间由 `configTOTAL_HEAP_SIZE` 设置。出现创建任务失败时先检查剩余 heap 与任务栈需求，再按 CubeIDE/FreeRTOS 配置调整，不改分配器算法。
