/**
  ******************************************************************************
  * @file    bsp_mpu6050.c
  * @brief   MPU6050 原始数据读取
  ******************************************************************************
  */
#include "bsp_mpu6050.h"
#include "i2c.h"

#define MPU_ADDR_W  (MPU_ADDR << 1)   /* 0xD0 */

/* 寄存器地址 */
#define REG_SMPLRT_DIV    0x19U
#define REG_CONFIG        0x1AU
#define REG_GYRO_CONFIG   0x1BU
#define REG_ACCEL_CONFIG  0x1CU
#define REG_ACCEL_XOUT_H  0x3BU
#define REG_PWR_MGMT_1    0x6BU
#define REG_WHO_AM_I      0x75U

#define I2C_TIMEOUT_MS    100U

static uint8_t write_reg(uint8_t reg, uint8_t val)
{
  if (HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR_W, reg, I2C_MEMADD_SIZE_8BIT,
                        &val, 1U, I2C_TIMEOUT_MS) != HAL_OK)
  {
    return 1U;
  }
  return 0U;
}

uint8_t mpu_whoami(void)
{
  uint8_t val = 0U;

  if (HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR_W, REG_WHO_AM_I, I2C_MEMADD_SIZE_8BIT,
                       &val, 1U, I2C_TIMEOUT_MS) != HAL_OK)
  {
    return 0U;
  }
  return (uint8_t)(val & 0x7FU);   /* 高 1 位为保留位 */
}

uint8_t mpu_init(void)
{
  uint8_t who;

  who = mpu_whoami();
  if (who != MPU_WHOAMI_VAL)
  {
    return who;                    /* 0 = 没应答，其它 = 型号不对 */
  }

  (void)write_reg(REG_PWR_MGMT_1, 0x00U);    /* 解除睡眠，内部 8 MHz 时钟 */
  HAL_Delay(50U);

  (void)write_reg(REG_SMPLRT_DIV, 4U);       /* 1 kHz / (1+4) = 200 Hz */
  (void)write_reg(REG_CONFIG, 3U);           /* DLPF_CFG=3：acc 44 Hz / gyro 42 Hz */
  (void)write_reg(REG_GYRO_CONFIG, 0x08U);   /* FS_SEL=1 → ±500 °/s，65.5 LSB/(°/s) */
  (void)write_reg(REG_ACCEL_CONFIG, 0x08U);  /* AFS_SEL=1 → ±4 g，8192 LSB/g */

  return MPU_WHOAMI_VAL;
}

uint8_t mpu_read_raw(mpu_raw_t *out)
{
  uint8_t buf[14];

  if (HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR_W, REG_ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT,
                       buf, 14U, I2C_TIMEOUT_MS) != HAL_OK)
  {
    return 1U;
  }

  out->ax   = (int16_t)(((uint16_t)buf[0]  << 8) | buf[1]);
  out->ay   = (int16_t)(((uint16_t)buf[2]  << 8) | buf[3]);
  out->az   = (int16_t)(((uint16_t)buf[4]  << 8) | buf[5]);
  out->temp = (int16_t)(((uint16_t)buf[6]  << 8) | buf[7]);
  out->gx   = (int16_t)(((uint16_t)buf[8]  << 8) | buf[9]);
  out->gy   = (int16_t)(((uint16_t)buf[10] << 8) | buf[11]);
  out->gz   = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);

  return 0U;
}
