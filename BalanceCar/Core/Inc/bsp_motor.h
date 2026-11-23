/**
  ******************************************************************************
  * @file    bsp_motor.h
  * @brief   TB6612FNG 电机输出（TIM2_CH3/CH4，20 kHz）
  ******************************************************************************
  * 通道对应关系（以 YB-EST01 V3.0 原理图为准）：
  *   A 通道：PWMA=PA2(TIM2_CH3)、AIN1=PB14、AIN2=PB15 → 驱动 M2 座
  *   B 通道：PWMB=PA3(TIM2_CH4)、BIN1=PB13、BIN2=PB12 → 驱动 M1 座
  * STBY 硬接 5 V，没有硬件关断；motor_stop() 只是软件停控。
  ******************************************************************************
  */
#ifndef __BSP_MOTOR_H
#define __BSP_MOTOR_H

#include "main.h"

/* 启动 TIM2 两路 PWM 并让输出为 0 */
void motor_init(void);

/* 入参范围 -1000 ~ 1000（‰ 占空比），正数 = 车轮向前。
 * l 对应 M1（B 通道），r 对应 M2（A 通道）。 */
void motor_set(int16_t l, int16_t r);

/* PWM=0 + 两个方向脚拉低：电机断电滑行 */
void motor_stop(void);

/* PWM=0 + 两个方向脚拉高：电机两端短接，阻尼刹车 */
void motor_brake(void);

#endif /* __BSP_MOTOR_H */
