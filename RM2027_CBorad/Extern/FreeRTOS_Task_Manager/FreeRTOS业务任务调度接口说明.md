# FreeRTOS 业务任务调度接口说明

本目录的 `Process_Manager.c/.h` 封装板级业务轮询。CubeIDE 生成的 `Core/Src/freertos.c` 从默认任务入口调用该模块。

当前模块只接管 CubeMX 生成的默认任务入口。任务数量、优先级、栈大小和其他 RTOS 参数仍由 CubeIDE 的 `.ioc` 配置生成。

| 接口 | 参数 | 功能 |
| --- | --- | --- |
| `Process_Manager_DefaultTask(argument)` | CubeMX 传入的任务参数，当前未使用 | 将任务优先级设为 Idle，并持续轮询当前板卡角色对应的业务模块 |

轮询周期由各被调业务模块自身控制。调整任务数量、优先级或栈大小时，在 CubeIDE 修改 RTOS 配置并生成任务入口，随后同步实现对应任务函数。当前默认任务入口尚未拆分为 ControlTask 和 DiagnosticsTask。

CubeIDE 和 PlatformIO 均从 `Middlewares/Third_Party/FreeRTOS/Source/` 编译内核。使用 CMSIS-RTOS2 接口时包含 `cmsis_os2.h`，使用原生 FreeRTOS 任务接口时包含 `FreeRTOS.h` 和 `task.h`。库文件由 CubeIDE 按 `.ioc` 配置生成。
