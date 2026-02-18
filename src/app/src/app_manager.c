/******************************************************************************
 * @file  app_manager.c
 * @brief   APP Layer - Main Application Manager
 *
 * @layer   APP (Application Layer)
 *
 * @description
 *   Main application coordinator - manages all APP modules.
 *   Coordinates: app_cooling, app_hmi, app_msg
 *
 *****************************************************************************/

#include "../../control/inc/control.h"  // APP can include CONTROL
#include "../inc/app.h"

/******************************************************************************
 * Private Data
 *****************************************************************************/

static app_state_t current_state = APP_STATE_INIT;
static uint32_t run_counter = 0;

/******************************************************************************
 * Public Functions
 *****************************************************************************/

/**
 * @brief Initialize application manager and all APP modules
 */
bool app_manager_init(void)
{
  // Initialize all APP modules

  if (!app_cooling_init()) {
    current_state = APP_STATE_ERROR;
    return false;
  }

  if (!app_hmi_init()) {
    current_state = APP_STATE_ERROR;
    return false;
  }

  if (!app_msg_init()) {
    current_state = APP_STATE_ERROR;
    return false;
  }

  // Set initial temperature setpoint (22.0°C)
  app_cooling_set_target(220);

  current_state = APP_STATE_RUNNING;
  return true;
}

/**
 * @brief Run application manager main loop
 *
 * Coordinates all APP modules in proper sequence
 */
void app_manager_run(void)
{
  if (current_state != APP_STATE_RUNNING) {
    return;
  }

  run_counter++;

  // 1. Process incoming USB messages first
  //  (may update setpoints or modes)
  app_msg_run();

  // 2. Read HMI inputs (buttons)
  //  (user commands take priority)
  app_hmi_run();

  // 3. Update cooling control
  //  (reads temperature, adjusts PWM)
  app_cooling_run();

  // Note: Each APP module calls CONTROL layer functions
  // APP modules do NOT call DRIVER or MCU-PERIPHERALS directly
}

/**
 * @brief Get application state
 */
app_state_t app_manager_get_state(void)
{
  return current_state;
}
