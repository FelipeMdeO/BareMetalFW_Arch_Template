/******************************************************************************
 * @file    template.h
 * @brief   Brief description of this module
 * @layer   [APP | CONTROL | DRIVER | MCU-PERIPHERALS]
 *
 * @description
 *   Detailed description of the module's purpose and functionality.
 *   Explain what this module does and its role in the system.
 *
 *****************************************************************************/

#ifndef TEMPLATE_H
#define TEMPLATE_H

/******************************************************************************
 * Includes
 *****************************************************************************/

#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * Public Constants
 *****************************************************************************/

#define TEMPLATE_CONSTANT_NAME 100

/******************************************************************************
 * Public Types
 *****************************************************************************/

/**
 * @brief Example enumeration
 */
typedef enum
{
  TEMPLATE_STATE_IDLE = 0,
  TEMPLATE_STATE_ACTIVE = 1,
  TEMPLATE_STATE_ERROR = 2
} template_state_t;

/**
 * @brief Example structure
 */
typedef struct
{
  uint32_t counter;
  bool enabled;
  template_state_t state;
} template_config_t;

/******************************************************************************
 * Public Function Prototypes
 *****************************************************************************/

/**
 * @brief Initialize the module
 * @return true if initialization successful, false otherwise
 */
bool template_init(void);

/**
 * @brief Main processing function
 * @details Called periodically from main loop
 */
void template_run(void);

/**
 * @brief Get module status
 * @param[out] status Pointer to status structure
 * @return true if status retrieved successfully, false otherwise
 */
bool template_get_status(template_config_t* status);

/**
 * @brief Set module configuration
 * @param[in] config Pointer to configuration structure
 * @return true if configuration successful, false otherwise
 */
bool template_set_config(const template_config_t* config);

#endif  // TEMPLATE_H
