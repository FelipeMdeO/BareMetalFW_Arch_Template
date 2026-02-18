/******************************************************************************
 * @file  actuator_driver.c
 * @brief   Actuator Driver with interface pattern
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   Driver for logical actuators (LEDs, Fan, Heater, Alarm).
 *   Provides abstraction over physical GPIO pins with logical naming.
 *   Uses interface pattern for better abstraction and testability.
 *
 * @rationale
 *   This driver exists in the DRIVER layer because it abstracts logical
 *   actuators, not just raw GPIO. It maps application-level concepts
 *   (STATUS_LED, FAN, HEATER) to physical hardware.
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"  // DRIVER can include MCU-PERIPHERALS
#include "../inc/driver.h"

/******************************************************************************
 * PIN MAPPING - Hardware Configuration
 * Maps logical actuator IDs to physical PORT/PIN
 ******************************************************************************/

typedef struct
{
  hal_gpio_port_t port;
  hal_gpio_pin_t pin;
} pin_mapping_t;

static const pin_mapping_t pin_map[5] = {
  {HAL_GPIO_PORT_A, HAL_GPIO_PIN_0},  // ACTUATOR_LED_STATUS
  {HAL_GPIO_PORT_A, HAL_GPIO_PIN_1},  // ACTUATOR_LED_ERROR
  {HAL_GPIO_PORT_B, HAL_GPIO_PIN_0},  // ACTUATOR_FAN
  {HAL_GPIO_PORT_B, HAL_GPIO_PIN_1},  // ACTUATOR_HEATER
  {HAL_GPIO_PORT_C, HAL_GPIO_PIN_0}   // ACTUATOR_ALARM
};

static bool actuator_initialized[5] = {false};

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static bool actuator_driver_init_impl(actuator_id_t actuator,
                                      actuator_mode_t mode);
static void actuator_driver_set_impl(actuator_id_t actuator, bool state);
static bool actuator_driver_get_impl(actuator_id_t actuator);
static void actuator_driver_toggle_impl(actuator_id_t actuator);
static bool actuator_driver_is_initialized_impl(actuator_id_t actuator);

/******************************************************************************
 * PRIVATE FUNCTIONS - Actuator Interface Implementation
 *****************************************************************************/

/**
 * @brief Initialize actuator (implementation)
 */
static bool actuator_driver_init_impl(actuator_id_t actuator,
                                      actuator_mode_t mode)
{
  if (actuator >= 5) {
    return false;
  }

  // Enable GPIO clock via MCU-PERIPHERALS
  hal_gpio_clock_enable(pin_map[actuator].port);

  // Convert mode
  hal_gpio_mode_t hal_mode =
    (mode == ACTUATOR_MODE_OUTPUT)         ? HAL_GPIO_MODE_OUTPUT_PUSHPULL
    : (mode == ACTUATOR_MODE_INPUT_PULLUP) ? HAL_GPIO_MODE_INPUT_PULLUP
                                           : HAL_GPIO_MODE_INPUT;

  // Configure pin via MCU-PERIPHERALS
  hal_gpio_init_pin(pin_map[actuator].port, pin_map[actuator].pin, hal_mode);

  actuator_initialized[actuator] = true;
  return true;
}

/**
 * @brief Set actuator state (implementation)
 */
static void actuator_driver_set_impl(actuator_id_t actuator, bool state)
{
  if (actuator >= 5 || !actuator_initialized[actuator]) {
    return;
  }

  // Write to hardware via MCU-PERIPHERALS
  if (state) {
    hal_gpio_set_pin(pin_map[actuator].port, pin_map[actuator].pin);
  } else {
    hal_gpio_clear_pin(pin_map[actuator].port, pin_map[actuator].pin);
  }
}

/**
 * @brief Get actuator state (implementation)
 */
static bool actuator_driver_get_impl(actuator_id_t actuator)
{
  if (actuator >= 5 || !actuator_initialized[actuator]) {
    return false;
  }

  // Read from hardware via MCU-PERIPHERALS
  return hal_gpio_read_pin(pin_map[actuator].port, pin_map[actuator].pin);
}

/**
 * @brief Toggle actuator state (implementation)
 */
static void actuator_driver_toggle_impl(actuator_id_t actuator)
{
  if (actuator >= 5 || !actuator_initialized[actuator]) {
    return;
  }

  // Toggle via MCU-PERIPHERALS
  hal_gpio_toggle_pin(pin_map[actuator].port, pin_map[actuator].pin);
}

/**
 * @brief Check if actuator is initialized (implementation)
 */
static bool actuator_driver_is_initialized_impl(actuator_id_t actuator)
{
  if (actuator >= 5) {
    return false;
  }

  return actuator_initialized[actuator];
}

/******************************************************************************
 * ACTUATOR INTERFACE INSTANCE (Singleton)
 *****************************************************************************/

static const actuator_interface_t actuator_interface = {
  .init = actuator_driver_init_impl,
  .set = actuator_driver_set_impl,
  .get = actuator_driver_get_impl,
  .toggle = actuator_driver_toggle_impl,
  .is_initialized = actuator_driver_is_initialized_impl};

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

/**
 * @brief Get actuator interface (singleton pattern)
 *
 * Upper layers (CONTROL) use this to access actuators:
 * const actuator_interface_t *actuator = actuator_driver_get_interface();
 * actuator->init(ACTUATOR_LED_STATUS, ACTUATOR_MODE_OUTPUT);
 * actuator->set(ACTUATOR_LED_STATUS, true);
 */
const actuator_interface_t* actuator_driver_get_interface(void)
{
  return &actuator_interface;
}
