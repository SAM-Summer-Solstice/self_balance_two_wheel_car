/**
  ******************************************************************************
  * @file    bsp_motor.c
  * @brief   TB6612FNG 电机输出
  ******************************************************************************
  */
#include "bsp_motor.h"
#include "tim.h"

/* M1 = B 通道（PWMB=PA3）；M2 = A 通道（PWMA=PA2） */
#define M1_IN1_PIN  GPIO_PIN_13   /* BIN1 */
#define M1_IN2_PIN  GPIO_PIN_12   /* BIN2 */
#define M2_IN1_PIN  GPIO_PIN_14   /* AIN1 */
#define M2_IN2_PIN  GPIO_PIN_15   /* AIN2 */

/* ARR = 49 → 比较值 0..50 对应 0..100% */
#define PWM_TOP     50U

static int16_t limit(int16_t v)
{
  if (v > 1000)
  {
    return 1000;
  }
  if (v < -1000)
  {
    return -1000;
  }
  return v;
}

static void motor_one(uint16_t in1, uint16_t in2, uint32_t channel, int16_t v)
{
  uint32_t cmp;

  v = limit(v);

  if (v > 0)
  {
    HAL_GPIO_WritePin(GPIOB, in1, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, in2, GPIO_PIN_RESET);
    cmp = ((uint32_t)v * PWM_TOP) / 1000U;
  }
  else if (v < 0)
  {
    HAL_GPIO_WritePin(GPIOB, in1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, in2, GPIO_PIN_SET);
    cmp = ((uint32_t)(-v) * PWM_TOP) / 1000U;
  }
  else
  {
    HAL_GPIO_WritePin(GPIOB, in1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, in2, GPIO_PIN_RESET);
    cmp = 0U;
  }

  __HAL_TIM_SET_COMPARE(&htim2, channel, cmp);
}

void motor_init(void)
{
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);   /* PWMA → M2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);   /* PWMB → M1 */
  motor_set(0, 0);
}

void motor_set(int16_t l, int16_t r)
{
  motor_one(M1_IN1_PIN, M1_IN2_PIN, TIM_CHANNEL_4, l);
  motor_one(M2_IN1_PIN, M2_IN2_PIN, TIM_CHANNEL_3, r);
}

void motor_stop(void)
{
  motor_set(0, 0);
}

void motor_brake(void)
{
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 0U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, 0U);
  HAL_GPIO_WritePin(GPIOB, M1_IN1_PIN | M1_IN2_PIN | M2_IN1_PIN | M2_IN2_PIN, GPIO_PIN_SET);
}
