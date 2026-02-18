/******************************************************************************
 * @file  hal_adc.c
 * @brief   ADC HAL implementation
 * @layer   MCU-PERIPHERALS *
 * @note  In real project, you would import vendor HAL libraries:
 *      - Silicon Labs: #include "em_adc.h"
 *      - STM32:    #include "stm32f4xx_hal_adc.h"
 *      - NXP:      #include "fsl_adc.h"
 *      - Microchip:  #include "plib_adc.h"
 *      - Texas Instr.: #include "driverlib/adc.h"
 * *****************************************************************************/

#include "../inc/mcu_hal.h"
#include <stdio.h>  // For simulation printf

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static bool adc_initialized = false;

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool hal_adc_init(void)
{
#ifdef SIMULATION
  adc_initialized = true;
  printf("[SIMULATION] ADC initialized\n");
  return true;
#else
  // Real hardware (Silicon Labs):
  // CMU_ClockEnable(cmuClock_ADC0, true);
  // ADC_Init_TypeDef init = ADC_INIT_DEFAULT;
  // ADC_Init(ADC0, &init);

  // Real hardware (STM32):
  // __HAL_RCC_ADC1_CLK_ENABLE();
  // hadc1.Instance = ADC1;
  // HAL_ADC_Init(&hadc1);
#endif
}

uint16_t hal_adc_read(hal_adc_channel_t channel)
{
#ifdef SIMULATION
  // Simulation: return value based on channel
  uint16_t value = 2048 + (channel * 100);
  printf("[SIMULATION] ADC read: channel %d = %u\n", channel, value);
  return value;
#else
  // Real hardware (Silicon Labs):
  // ADC_Start(ADC0, adcStartSingle);
  // while (ADC0->STATUS & ADC_STATUS_SINGLEACT);
  // return ADC_DataSingleGet(ADC0);

  // Real hardware (STM32):
  // HAL_ADC_Start(&hadc1);
  // HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
  // return HAL_ADC_GetValue(&hadc1);
#endif
}

bool hal_adc_is_ready(void)
{
  return adc_initialized;
}
