# 麦轮运动解算接口速查表

| 函数 | 参数意义 | 用途 |
| --- | --- | --- |
| `MecanumWheel_Inverse(&geometry, &velocity, &wheels)` | 几何尺寸、车体速度、输出轮速 | 车体速度逆解为 FR、FL、RL、RR 输出轴 rad/s |
| `MecanumWheel_Forward(&geometry, &wheels, &velocity)` | 几何尺寸、四轮 rad/s、输出车体速度 | 根据四轮速度正解车体 m/s 与 rad/s |

| 类型或字段 | 参数意义 |
| --- | --- |
| `WheelRadiusM` | 有效滚动半径，m |
| `WheelbaseM` | 前后轮轴中心距全长，m |
| `TrackWidthM` | 左右轮中心距全宽，m |
| `ForwardMps` | 车体前进速度，m/s，前为正 |
| `LeftMps` | 车体左移速度，m/s，左为正 |
| `YawRadps` | 车体角速度，rad/s，逆时针为正 |
| `WheelSpeed_TypeDef.Radps[]` | 四轮输出轴角速度，按右前、左前、左后、右后排列 |

两个函数成功返回 `true`，参数或计算结果无效返回 `false`，失败时保留输出原值。
