/******************************************************************************
 * @file  temperature_control.c
 * @brief   Temperature control implementation
 * @layer   CONTROL (Control Layer)
 *****************************************************************************/

#include "../../driver/inc/driver.h"  // CONTROL can include DRIVER
#include "../inc/control.h"
#include <stddef.h>

/******************************************************************************
 * PRIVATE CONSTANTS
 *****************************************************************************/

#define TEMP_HYSTERESIS 20         // 2.0°C hysteresis
#define TEMP_DEFAULT_SETPOINT 250  // 25.0°C

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static temp_control_status_t control_status = {.current_temp = 0,
                                               .setpoint =
                                                 TEMP_DEFAULT_SETPOINT,
                                               .mode = TEMP_CONTROL_MODE_OFF,
                                               .fan_active = false,
                                               .heater_active = false};

static bool control_initialized = false;

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static void control_algorithm(void);

/******************************************************************************
 * PRIVATE FUNCTIONS - Control Logic
 *****************************************************************************/

/**
 * @brief ON/OFF control algorithm with hysteresis
 * @note Simple algorithm - in real project could be PID
 */
static void control_algorithm(void)
{
  int16_t error = control_status.setpoint - control_status.current_temp;

  switch (control_status.mode) {
  case TEMP_CONTROL_MODE_COOLING:
    // Cooling mode: turn on fan if too hot
    if (error < -TEMP_HYSTERESIS) {
      control_status.fan_active = true;
    } else if (error > TEMP_HYSTERESIS) {
      control_status.fan_active = false;
    }
    control_status.heater_active = false;
    break;

  case TEMP_CONTROL_MODE_HEATING:
    // Heating mode: turn on heater if too cold
    if (error > TEMP_HYSTERESIS) {
      control_status.heater_active = true;
    } else if (error < -TEMP_HYSTERESIS) {
      control_status.heater_active = false;
    }
    control_status.fan_active = false;
    break;

  case TEMP_CONTROL_MODE_AUTO:
    // Automatic mode: decide between heating and cooling
    if (error > TEMP_HYSTERESIS) {
      control_status.heater_active = true;
      control_status.fan_active = false;
    } else if (error < -TEMP_HYSTERESIS) {
      control_status.fan_active = true;
      control_status.heater_active = false;
    } else {
      // Within range: turn off everything
      control_status.fan_active = false;
      control_status.heater_active = false;
    }
    break;

  case TEMP_CONTROL_MODE_OFF:
  default:
    // Turn off everything
    control_status.fan_active = false;
    control_status.heater_active = false;
    break;
  }
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool temperature_control_init(void)
{
  // Initialize sensor driver (CONTROL calling DRIVER)
  if (!temperature_sensor_init()) {
    return false;
  }

  // Reset status
  control_status.current_temp = 0;
  control_status.mode = TEMP_CONTROL_MODE_OFF;
  control_status.fan_active = false;
  control_status.heater_active = false;

  control_initialized = true;

  return true;
}

void temperature_control_set_setpoint(int16_t setpoint)
{
  control_status.setpoint = setpoint;
}

void temperature_control_set_mode(temp_control_mode_t mode)
{
  control_status.mode = mode;
}

bool temperature_control_update(void)
{
  if (!control_initialized) {
    return false;
  }

  // 1. Read temperature from sensor (CONTROL calling DRIVER)
  int16_t temp;
  sensor_status_t status = temperature_sensor_read(&temp);

  if (status != SENSOR_STATUS_OK) {
    return false;
  }

  // 2. Store read temperature
  control_status.current_temp = temp;

  // 3. Apply control algorithm (business logic)
  control_algorithm();

  return true;
}

bool temperature_control_get_status(temp_control_status_t* status)
{
  if (status == NULL || !control_initialized) {
    return false;
  }

  *status = control_status;
  return true;
}

void temperature_control_apply_outputs(bool fan_enable, bool heater_enable)
{
  // CONTROL activates actuators via control module
  actuator_control_set_fan(fan_enable);
  actuator_control_set_heater(heater_enable);
}
