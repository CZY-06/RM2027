# CMSIS 系统初始化模板说明

本目录保存 CMSIS 系统初始化参考模板。工程实际使用的 `system_stm32f4xx.c` 位于 `Core/Src/`，用于系统时钟变量和 CMSIS 初始化接口。

该模板不参与应用层 PID 或机构调参。修改时钟后应检查 `SystemCoreClock` 与 HAL 定时基准。
