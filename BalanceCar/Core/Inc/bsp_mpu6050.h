/**
  ******************************************************************************
  * @file    bsp_mpu6050.h
  * @brief   MPU6050 原始数据读取（I2C1 @ PB8/PB9，400 kHz，地址 0x68）
  ******************************************************************************
  * 配置：SMPLRT_DIV=4（200 Hz）、DLPF=3（acc 44 Hz / gyro 42 Hz）、
  *       陀螺 ±500 °/s、加计 ±4 g。姿态解算在 est_attitude 里做，这里只出原始值。
  ******************************************************************************
  */
#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "main.h"

#define MPU_ADDR        0x68U   /* AD0 接地 */
#define MPU_WHOAMI_VAL  0x68U   /* 只读 6 位后的期望值 */

typedef struct
{
  int16_t ax;
  int16_t ay;
  int16_t az;
  int16_t temp;
  int16_t gx;
  int16_t gy;
  int16_t gz;
} mpu_raw_t;

/* 读 0x75；通信正常返回芯片应答（0x68），读不到返回 0 */
uint8_t mpu_whoami(void);

/* 读 WHO_AM_I + 写配置寄存器。返回 0x68 表示成功，其它值表示失败原因 */
uint8_t mpu_init(void);

/* 一次性读 14 字节（0x3B 起）。返回 0 = 成功，1 = I2C 失败 */
uint8_t mpu_read_raw(mpu_raw_t *out);

#endif /* __BSP_MPU6050_H */
