#include "OmniWheel.h"
#include <math.h>
#include <stddef.h>

/* 45° 对称布局：sin(45°) = cos(45°) = 1/√2，正解还原平移时使用其倒数 √2。 */
#define OMNI_COS_45_DEG       0.7071067812f  /*!< cos(45°)，用于将底盘平移速度投影到轮速方向。 */
#define OMNI_INV_COS_45_DEG   1.4142135624f  /*!< cos(45°) 的倒数，用于由轮速反算底盘平移速度。 */

static bool ValidGeometry(const OmniWheel_InitTypeDef *g)
{
  return g != NULL && isfinite(g->WheelRadiusM) && g->WheelRadiusM > 0.0f &&
         isfinite(g->CentreDistanceM) && g->CentreDistanceM > 0.0f;
}

/**
  * @brief  逆解，将车体速度投影到四轮并除以车轮半径。
  * @param  geometry 实测底盘几何参数。
  * @param  velocity 底盘中心的车体系速度。
  * @param  wheels 接收四轮输出轴转速。
  * @retval true 成功；false 参数无效或结果溢出，输出保留原值。
  */
bool OmniWheel_Inverse(const OmniWheel_InitTypeDef *geometry,
                  const ChassisVelocity_TypeDef *velocity, WheelSpeed_TypeDef *wheels)
{
  if (!ValidGeometry(geometry) || velocity == NULL || wheels == NULL)
  {
    return false;
  }
  /* 将前进、左移速度分别投影到与车体轴成 45° 的车轮驱动方向。 */
  float x = OMNI_COS_45_DEG * velocity->ForwardMps;
  float y = OMNI_COS_45_DEG * velocity->LeftMps;
  /* 原地旋转的轮心切向速度 = 车体角速度 × 中心到轮心的距离。 */
  float turn = velocity->YawRadps * geometry->CentreDistanceM;
  float r = geometry->WheelRadiusM;
  WheelSpeed_TypeDef result = {.Radps = {
    (x + y + turn) / r, (-x + y + turn) / r, (-x - y + turn) / r, (x - y + turn) / r
  }};
  for (unsigned i = 0; i < WHEEL_COUNT; ++i)
  {
    if (!isfinite(result.Radps[i])) return false;
  }
  *wheels = result;
  return true;
}

/**
  * @brief  正解，根据四轮实际转速估计车体速度，假设轮地接触无滑移。
  * @param  geometry 与逆解相同的几何参数。
  * @param  wheels 已换算到车轮轴且方向符合本模块约定的角速度。
  * @param  velocity 接收车体系速度。
  * @retval true 成功；false 参数无效或结果溢出，输出保留原值。
  */
bool OmniWheel_Forward(const OmniWheel_InitTypeDef *geometry,
                  const WheelSpeed_TypeDef *wheels, ChassisVelocity_TypeDef *velocity)
{
  if (!ValidGeometry(geometry) || wheels == NULL || velocity == NULL)
  {
    return false;
  }
  /* 轮速(rad/s) × 半径(m) 得到轮缘速度(m/s)。0.25 = 1/4，用于对四轮的带符号贡献取平均。 */
  float scale = 0.25f * geometry->WheelRadiusM;
  float fr = wheels->Radps[WHEEL_FRONT_RIGHT] * scale;
  float fl = wheels->Radps[WHEEL_FRONT_LEFT] * scale;
  float rl = wheels->Radps[WHEEL_REAR_LEFT] * scale;
  float rr = wheels->Radps[WHEEL_REAR_RIGHT] * scale;
  /* 按轮向加减后取平均，平移分量再除以 cos(45°)，还原到车体坐标轴。 */
  ChassisVelocity_TypeDef result = {
    .ForwardMps = (fr - fl - rl + rr) * OMNI_INV_COS_45_DEG,
    .LeftMps = (fr + fl - rl - rr) * OMNI_INV_COS_45_DEG,
    .YawRadps = (fr + fl + rl + rr) / geometry->CentreDistanceM
  };
  if (!isfinite(result.ForwardMps) || !isfinite(result.LeftMps) || !isfinite(result.YawRadps))
  {
    return false;
  }
  *velocity = result;
  return true;
}
