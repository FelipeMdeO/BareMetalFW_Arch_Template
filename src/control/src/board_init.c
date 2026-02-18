/******************************************************************************
 * @file  board_init.c
 * @brief   Board Initialization - CONTROL Layer
 *
 * @layer   CONTROL (Control/Business Logic Layer)
 *
 * @description
 *   Initializes all board-level hardware and peripherals.
 *   This module acts as a bridge between APP and MCU-PERIPHERALS,
 *   following the architecture rules where APP should not directly
 *   call MCU-PERIPHERALS functions.
 *
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"  // CONTROL can include MCU-PERIPHERALS
#include "../inc/control.h"
#include <stddef.h>

/******************************************************************************
 * External Functions from MCU-PERIPHERALS Layer
 *****************************************************************************/

// Forward declaration - implemented in MCU-PERIPHERALS layer
extern bool mcu_peripheral_init(void);

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

/**
 * @brief Initialize board hardware and peripherals
 *
 * This function is called by the APP layer at system startup.
 * It initializes all MCU peripherals by calling the MCU-PERIPHERALS layer.
 *
 * Following the architecture:
 *   APP → board_init() [CONTROL] → mcu_peripheral_init() [MCU-PERIPHERALS]
 *
 * This prevents APP from directly accessing MCU-PERIPHERALS layer.
 *
 * @return true if initialization successful, false otherwise
 */
bool board_init(void)
{
  // Initialize MCU peripherals (GPIO, ADC, UART, I2C, etc.)
  // CONTROL calling MCU-PERIPHERALS
  if (!mcu_peripheral_init()) {
    return false;  // Peripheral initialization failed
  }

  // Could add board-specific initialization here:
  // - External chip initialization
  // - Board power management setup
  // - External memory configuration
  // - Board-specific sensor calibration

  return true;
}
