# 烧录方式

从 C 板工程根目录运行。项目目录按功能使用英文名称，多词用下划线连接，DAP 等缩写保留大写。

默认按原 PlatformIO 命令逐板烧录。根目录默认环境为 `cboard_lower`，两块探针同时连接时，直接上传前请确保下载器指向对应实物。

| 操作 | 命令 |
| --- | --- |
| 编译正式下板 | `pio run -e cboard_lower` |
| 烧录正式下板 | `pio run -e cboard_lower -t upload` |
| 编译正式上板 | `pio run -e cboard_upper` |
| 烧录正式上板 | `pio run -e cboard_upper -t upload` |
| 烧录当前底盘航向联调版 | `pio run -e cboard_heading_debug -t upload` |
| 烧录当前云台折叠联调版 | `pio run -c Test/Gimbal_Test/angle_platformio.ini -e cboard_fold_angle_upper -t upload` |
| 按探针序列号依次更新两块联调板（快捷入口） | `./flash`，见[双 DAP 接口](Dual_DAP/README.md) |
| 明确选择单 DAP | `./flash single`，见[单 DAP 接口](Single_DAP/README.md) |

默认双 DAP 裸机联调组合为下板 `cboard_heading_debug`、上板 `cboard_fold_angle_upper`。烧录前断开执行机构动力，保持控制板供电。单 DAP 升级还需释放下板串口。

固件布局、应用唤起接口和协议宏见[单 DAP 接口速查](Single_DAP/接口速查表.md)。主机验证代码在 [Test/Flashing_Methods](../Test/Flashing_Methods)。
