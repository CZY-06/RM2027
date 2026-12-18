# PlatformIO 自定义开发板参数说明

本目录保存 `rm_cboard_f407igh6.json`，定义 RoboMaster C 型板的 MCU、Flash、调试探针和构建目标。根 `platformio.ini` 通过 board 名称引用它。

只有更换板卡 MCU、内存布局或默认调试器时才改板卡描述。修改后先运行 `pio project config` 并构建默认环境，确认 linker script 与实际芯片一致。
