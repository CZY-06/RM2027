# CubeMX 外设初始化与任务入口说明

本目录实现时钟、GPIO、DMA、CAN、SPI、TIM、UART 初始化和中断回调。`main.c` 是启动顺序入口，`freertos.c` 创建 CubeMX 配置的任务并把默认任务转交到 `Extern/FreeRTOS_Task_Manager/`。

| 文件组 | 函数/接口 | 参数调试位置 |
| --- | --- | --- |
| `can.c`, `usart.c`, `spi.c`, `tim.c`, `dma.c` | `MX_*_Init()` | 总线速率、引脚、DMA 模式、优先级在 CubeIDE/.ioc 修改 |
| `freertos.c` | `MX_FREERTOS_Init()`, `StartDefaultTask()` | 任务栈、优先级和入口在 CubeIDE 配置 |
| `stm32f4xx_it.c` | IRQHandler 与 HAL 中断分发 | 中断实现留在生成层，业务处理调用模块接口 |

不要把机构控制轮询直接塞进初始化函数。
