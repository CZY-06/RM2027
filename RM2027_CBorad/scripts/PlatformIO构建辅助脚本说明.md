# PlatformIO 构建辅助脚本说明

本目录的 `platformio_link.py` 为 PlatformIO 调用外部工程源文件提供链接/路径辅助。输入、输出和触发方式见脚本注释及 `platformio.ini` 中的调用位置。

仅当工程目录布局或 PIO 构建目录策略变化时调整。修改后运行根目录 `pio run`，并检查生成文件没有落入源码目录。
