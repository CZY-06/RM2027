# CubeIDE 生成的中间件依赖说明

本目录存放 CubeIDE 根据 `.ioc` 生成的中间件。当前包含 [FreeRTOS 内核与 CMSIS-RTOS2 适配](Third_Party/FreeRTOS/FreeRTOS源码组织说明.md)，CubeIDE 和 PlatformIO 共用这份源码。

上层代码通过 `cmsis_os2.h` 或 FreeRTOS 原生头文件调用库。任务参数在 CubeIDE 配置并生成到 `Core/`，板级业务轮询在 [Extern](../Extern/FreeRTOS_Task_Manager/FreeRTOS业务任务调度接口说明.md)。调整配置后可直接生成并重新构建。
