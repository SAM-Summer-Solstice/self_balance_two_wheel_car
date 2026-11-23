/**
  ******************************************************************************
  * @file    bsp_encoder.c
  * @brief   编码器增量读取
  ******************************************************************************
  */
#include "bsp_encoder.h"
#include "tim.h"

static uint16_t s_last_m1;
static uint16_t s_last_m2;

void encoder_init(void)
{
  HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);

  __HAL_TIM_SET_COUNTER(&htim3, 0U);
  __HAL_TIM_SET_COUNTER(&htim4, 0U);
  s_last_m1 = 0U;
  s_last_m2 = 0U;
}

void encoder_read_delta(int16_t *l, int16_t *r)
{
  uint16_t now;

  now = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
  *l = (int16_t)(now - s_last_m1);   /* 无符号相减再转有符号，天然处理回绕 */
  s_last_m1 = now;

  now = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
  *r = (int16_t)(now - s_last_m2);
  s_last_m2 = now;
}

void encoder_reset(void)
{
  __HAL_TIM_SET_COUNTER(&htim3, 0U);
  __HAL_TIM_SET_COUNTER(&htim4, 0U);
  s_last_m1 = 0U;
  s_last_m2 = 0U;
}
