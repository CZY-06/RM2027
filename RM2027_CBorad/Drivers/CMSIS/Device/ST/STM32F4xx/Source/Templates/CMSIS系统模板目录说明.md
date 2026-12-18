# CMSIS 系统模板目录说明

本目录保存 ST 提供的 CMSIS system 初始化模板。本工程编译实际使用的系统文件位于 `Core/Src/system_stm32f4xx.c`。

修改系统时钟后检查 `SystemCoreClock` 更新和 HAL tick。该模板目录不放置应用逻辑。