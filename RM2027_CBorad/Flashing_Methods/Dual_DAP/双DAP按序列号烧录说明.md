# 双 DAP 按序列号烧录说明

本目录封装两只 DAP 的识别、构建、写入、校验与复位流程。脚本参数用于指定上下板探针序列号和操作阶段；仅在探针分配或烧录流程变化时调整。

在 `RM2027_CBorad` 工程根目录执行。日常使用原来的 PlatformIO 命令，分别选择上下板环境。

## 正式固件逐板编译和烧录

| 操作 | 下 C 板 | 上 C 板 |
| --- | --- | --- |
| 编译 | `pio run -e cboard_lower` | `pio run -e cboard_upper` |
| 编译并烧录 | `pio run -e cboard_lower -t upload` | `pio run -e cboard_upper -t upload` |

根目录默认环境是 `cboard_lower`，所以 `pio run` 等价于 `pio run -e cboard_lower`。`platformio run --target upload` 是默认下板的烧录简写。

`-e` 选择固件环境。原命令没有指定探针序列号，逐板上传时请只让电脑连接目标板的 DAP，两块板各自的 SWD 接线可以保留。正式固件输出路径见[双 C 板角色编译切换说明](../../双C板角色编译切换说明.md)。

## 两只 DAP 同时连接时烧录联调固件

快捷入口按 USB 序列号选择探针。下板 `507874000034` 对应 `cboard_heading_debug`，上板 `305410062834` 对应 `cboard_fold_angle_upper`。

| 命令 | 用途 |
| --- | --- |
| `./flash` 或 `./flash dual` | 预检两只探针和两块板的 Flash，构建两份固件，先下板、后上板，分别校验并复位 |
| `./flash check` | 仅编译默认的裸机联调固件，不访问 USB |
| `./flash --lower-serial 507874000034 --upper-serial 305410062834` | 显式指定探针，换探针时按物理 SWD 接线替换相应值 |

快捷入口在两块裸机板上分别写入联调 ELF，起始地址为 `0x08000000`。检测到可识别的单 DAP 引导时会在写入前停止。保留引导使用 `./flash single`。

两只序列号须不同。找不到探针、检测到不匹配的引导角色、校验失败时停止。裸机板没有可靠的角色标记，首次使用请核对 SWD 接线。若上板步骤失败，下板可能已经更新，修复后重新执行。OpenOCD 优先取自 PATH，其次使用 PlatformIO 安装的 tool-openocd。
