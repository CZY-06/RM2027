/**
  * @file    Board_Config.h
  * @brief   双 C 板角色编译选择。
  */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H                    /*!< 防止重复包含 Board_Config.h。 */

#define RM2027_ROLE_LOWER 1U              /*!< 下板固件的编译角色，负责底盘、拨盘和 Yaw 轴。 */
#define RM2027_ROLE_UPPER 2U              /*!< 上板固件的编译角色，负责上板云台和摩擦轮。 */

/* 1 编译底盘、拨弹和 Yaw 板。2 编译云台与摩擦轮板。 */
#ifndef RM2027_BOARD_ROLE
#define RM2027_BOARD_ROLE RM2027_ROLE_LOWER  /*!< 构建时未指定板角色时，默认编译下板固件。 */
#endif

#if (RM2027_BOARD_ROLE != RM2027_ROLE_LOWER) && \
    (RM2027_BOARD_ROLE != RM2027_ROLE_UPPER)
#error "RM2027_BOARD_ROLE must be 1 or 2"
#endif

#endif /* BOARD_CONFIG_H */
