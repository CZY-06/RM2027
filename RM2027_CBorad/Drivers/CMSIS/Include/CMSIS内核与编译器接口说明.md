# CMSIS 内核与编译器接口说明

本目录包含 ARM Cortex-M 内核寄存器接口、CMSIS 编译器抽象、版本定义和可选 MPU/TrustZone 头文件。STM32F407 工程实际使用 Cortex-M4 与 GCC 对应接口。

函数、寄存器和宏按 CMSIS 版本提供。通常由 HAL/启动代码使用，工程无运行期调参项。升级 CMSIS 时需与芯片支持包和编译器适配保持一致。
