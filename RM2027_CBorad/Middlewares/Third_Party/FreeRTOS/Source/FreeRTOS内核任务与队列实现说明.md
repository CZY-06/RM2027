# FreeRTOS 内核任务与队列实现说明

本目录保存任务调度器、队列、事件组、软件定时器、流缓冲区及链表实现。应用接口声明位于同级 `include/`，CMSIS 包装位于 `CMSIS_RTOS_V2/`。

应用通过 FreeRTOS/CMSIS API 使用内核功能。参数在 CubeIDE 和 `FreeRTOSConfig.h` 中配置，内核算法不在此目录调参。
