# FreeRTOS GCC 端口说明

本目录用于存放 GCC 编译器下的 FreeRTOS CPU 移植实现。当前使用 `ARM_CM4F/`，适配 Cortex-M4F 和硬件浮点 ABI。

编译选项、FPU 与 ABI 应与工程 toolchain 一致，不在端口源码中调整业务任务参数。
