/******************************************************************************
 * @file  hal_uart.c
 * @brief   UART HAL implementation
 * @layer   MCU-PERIPHERALS *
 * @note  In real project, you would import vendor HAL libraries:
 *      - Silicon Labs: #include "em_usart.h"
 *      - STM32:    #include "stm32f4xx_hal_uart.h"
 *      - NXP:      #include "fsl_uart.h"
 *      - Microchip:  #include "plib_uart.h"
 *      - Texas Instr.: #include "driverlib/uart.h"
 * *****************************************************************************/

#include "../inc/mcu_hal.h"
#include <stdio.h>  // For simulation printf

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool hal_uart_init(hal_uart_baudrate_t baudrate)
{
#ifdef SIMULATION
  printf("[SIMULATION] UART initialized with baudrate %d\n", (int) baudrate);
  return true;
#else
  // Real hardware (Silicon Labs):
  // CMU_ClockEnable(cmuClock_USART0, true);
  // USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;
  // init.baudrate = baudrate;
  // USART_InitAsync(USART0, &init);

  // Real hardware (STM32):
  // huart1.Instance = USART1;
  // huart1.Init.BaudRate = baudrate;
  // HAL_UART_Init(&huart1);
#endif
}

void hal_uart_transmit_byte(uint8_t data)
{
#ifdef SIMULATION
  printf("[SIMULATION] UART TX: 0x%02X ('%c')\n", data,
         (data >= 32 && data < 127) ? data : '.');
#else
  // Real hardware (Silicon Labs):
  // USART_Tx(USART0, data);

  // Real hardware (STM32):
  // HAL_UART_Transmit(&huart1, &data, 1, HAL_MAX_DELAY);
#endif
}

bool hal_uart_data_available(void)
{
#ifdef SIMULATION
  // Simulation: no data available
  return false;
#else
  // Real hardware (Silicon Labs):
  // return (USART0->STATUS & USART_STATUS_RXDATAV) != 0;

  // Real hardware (STM32):
  // return __HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE);
#endif
}

uint8_t hal_uart_receive_byte(void)
{
#ifdef SIMULATION
  printf("[SIMULATION] UART RX: no data available\n");
  return 0;
#else
  // Real hardware (Silicon Labs):
  // return USART_Rx(USART0);

  // Real hardware (STM32):
  // uint8_t data;
  // HAL_UART_Receive(&huart1, &data, 1, HAL_MAX_DELAY);
  // return data;
#endif
}
