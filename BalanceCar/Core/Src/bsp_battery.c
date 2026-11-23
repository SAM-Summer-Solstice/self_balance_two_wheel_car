/**
  ******************************************************************************
  * @file    bsp_battery.c
  * @brief   电池电压检测
  ******************************************************************************
  */
#include "bsp_battery.h"
#include "adc.h"

void battery_init(void)
{
  HAL_ADCEx_Calibration_Start(&hadc1);
}

uint16_t battery_raw(void)
{
  uint16_t raw = 0U;

  if (HAL_ADC_Start(&hadc1) != HAL_OK)
  {
    return 0U;
  }
  if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK)
  {
    raw = (uint16_t)HAL_ADC_GetValue(&hadc1);
  }
  HAL_ADC_Stop(&hadc1);

  return raw;
}

uint16_t battery_mv(void)
{
  uint32_t v_adc_mv;
  uint32_t v_bat_mv;

  v_adc_mv = ((uint32_t)battery_raw() * 3300U) / 4095U;
  /* 分压比 (10 + 3.3) / 3.3 ≈ 4.03，再加肖特基压降 300 mV */
  v_bat_mv = (v_adc_mv * 403U) / 100U + 300U;

  return (uint16_t)v_bat_mv;
}
