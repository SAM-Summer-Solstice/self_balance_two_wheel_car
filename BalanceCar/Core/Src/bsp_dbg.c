/**
  ******************************************************************************
  * @file    bsp_dbg.c
  * @brief   调试串口打印，走 USART1（PA9/PA10 → CH340）
  ******************************************************************************
  */
#include "bsp_dbg.h"
#include "usart.h"

#include <stdarg.h>
#include <stdio.h>

#define DBG_BUF_SIZE 160U

static char s_tx[DBG_BUF_SIZE];

void dbg_init(void)
{
  /* USART1 已在 MX_USART1_UART_Init() 里配好，这里不需要额外动作 */
}

void dbg_printf(const char *fmt, ...)
{
  va_list ap;
  int len;

  va_start(ap, fmt);
  len = vsnprintf(s_tx, (size_t)DBG_BUF_SIZE, fmt, ap);
  va_end(ap);

  if (len <= 0)
  {
    return;
  }
  if ((uint32_t)len >= DBG_BUF_SIZE)
  {
    len = (int)(DBG_BUF_SIZE - 1U);   /* 超长只发前半截，不越界 */
  }
  HAL_UART_Transmit(&huart1, (uint8_t *)s_tx, (uint16_t)len, 200U);
}
