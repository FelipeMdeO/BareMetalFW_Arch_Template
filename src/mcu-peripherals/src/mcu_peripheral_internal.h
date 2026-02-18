/******************************************************************************
 * @file  mcu_peripheral_internal.h
 * @brief   MCU-PERIPHERALS Layer - Internal Interface
 * 
 * @layer   MCU-PERIPHERALS (Hardware Abstraction Layer)
 * 
 * @description
 *   This header contains internal functions that are shared between
 *   different source files within the MCU-PERIPHERALS layer, but should
 *   NOT be exposed to upper layers (APP, CONTROL, DRIVER).
 * 
 *   Use this header for:
 *   - Cross-module initialization functions
 *   - Internal helper functions shared between peripherals
 *   - Configuration functions used during mcu_peripheral_init()
 * 
 * @note  This header should ONLY be included by .c files inside
 *      src/mcu-peripherals/src/ directory.
 * 
 *****************************************************************************/

#ifndef MCU_PERIPHERAL_INTERNAL_H
#define MCU_PERIPHERAL_INTERNAL_H

#include "../inc/mcu_hal.h"

/******************************************************************************
 * GPIO Internal Functions
 *****************************************************************************/

/**
 * @brief Initialize GPIO mapping from configuration
 * 
 * This function is called internally by mcu_peripheral_init() to set up
 * the GPIO ID mapping. Upper layers use GPIO IDs, this layer handles
 * the physical mapping to PORT/PIN.
 * 
 * @param config Array of GPIO configurations
 * @param count Number of configurations
 * @return true if successful, false otherwise
 */
bool hal_gpio_init_from_config(const gpio_config_t *config, uint8_t count);

/******************************************************************************
 * Future Internal Functions
 *****************************************************************************/

// Add other internal functions here as needed:
// - ADC internal calibration functions
// - UART internal buffer management
// - I2C internal state machine functions
// - Timer internal configuration helpers

#endif /* MCU_PERIPHERAL_INTERNAL_H */
