# FreeRTOS 可移植层说明

本目录保存 FreeRTOS 面向具体编译器、CPU 架构和内存分配策略的移植实现。当前工程需要 GCC ARM_CM4F 端口及 `heap_4` 内存管理。

更换芯片内核或编译器时选择匹配的端口和 heap 实现，并同步 PlatformIO/CubeIDE 源文件配置。
