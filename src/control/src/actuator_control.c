/******************************************************************************
 * @file  actuator_control.c
 * @brief   Actuator control implementation
 * @layer   CONTROL
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"  // CONTROL can call MCU-PERIPHERALS
#include "../inc/control.h"

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool actuator_control_init(void)
{
  // MCU-PERIPHERALS already initialized all GPIO pins during
  // mcu_peripheral_init() CONTROL layer only verifies initialization status

  if (!mcu_gpio_is_initialized()) {
    return false;  // GPIO peripheral not ready
  }

  // Initial state: LEDs off, actuators off
  hal_gpio_clear_by_id(GPIO_ID_STATUS_LED);
  hal_gpio_clear_by_id(GPIO_ID_ERROR_LED);
  hal_gpio_clear_by_id(GPIO_ID_FAN_CONTROL);
  hal_gpio_clear_by_id(GPIO_ID_HEATER_CONTROL);

  return true;
}

void actuator_control_set_fan(bool enable)
{
  if (enable) {
    hal_gpio_set_by_id(GPIO_ID_FAN_CONTROL);
  } else {
    hal_gpio_clear_by_id(GPIO_ID_FAN_CONTROL);
  }
}

void actuator_control_set_heater(bool enable)
{
  if (enable) {
    hal_gpio_set_by_id(GPIO_ID_HEATER_CONTROL);
  } else {
    hal_gpio_clear_by_id(GPIO_ID_HEATER_CONTROL);
  }
}

void actuator_control_set_led_status(bool enable)
{
  if (enable) {
    hal_gpio_set_by_id(GPIO_ID_STATUS_LED);
  } else {
    hal_gpio_clear_by_id(GPIO_ID_STATUS_LED);
  }
}

void actuator_control_set_led_error(bool enable)
{
  if (enable) {
    hal_gpio_set_by_id(GPIO_ID_ERROR_LED);
  } else {
    hal_gpio_clear_by_id(GPIO_ID_ERROR_LED);
  }
}

void actuator_control_toggle_led_status(void)
{
  hal_gpio_toggle_by_id(GPIO_ID_STATUS_LED);
}

void actuator_control_toggle_led_error(void)
{
  hal_gpio_toggle_by_id(GPIO_ID_ERROR_LED);
}
