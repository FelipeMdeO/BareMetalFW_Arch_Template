/******************************************************************************
 * @file  hmi_control.c
 * @brief   CONTROL Layer - HMI Control Module
 *
 * @layer   CONTROL (Control/Business Logic Layer)
 *
 * @description
 *   Interface between APP HMI and DRIVER/MCU-PERIPHERALS.
 *   Implements button debounce logic and LED control.
 *   Actually reads physical buttons and drives LEDs.
 *
 *****************************************************************************/

#include "../../driver/inc/driver.h"            // CONTROL can include DRIVER
#include "../../mcu-peripherals/inc/mcu_hal.h"  // CONTROL can include MCU-PERIPHERALS
#include "../inc/control.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/******************************************************************************
 * Private Constants
 *****************************************************************************/

#define BUTTON_COUNT 3  // START, STOP, MODE

/******************************************************************************
 * Private Data
 *****************************************************************************/

static bool leds_initialized = false;

// Button GPIO mapping (logical IDs - no physical port/pin knowledge)
typedef enum
{
  BUTTON_START = GPIO_ID_BUTTON_START,
  BUTTON_STOP = GPIO_ID_BUTTON_STOP,
  BUTTON_MODE = GPIO_ID_BUTTON_MODE
} button_id_t;

/******************************************************************************
 * Public Functions
 ******************************************************************************/

/**
 * @brief Initialize HMI control
 *
 * Verifies that GPIO peripherals are initialized by MCU-PERIPHERALS layer.
 * Does NOT initialize GPIO pins - that's done by mcu_peripheral_init().
 * Works only with logical GPIO IDs - no physical PORT/PIN knowledge.
 */
bool hmi_control_init(void)
{
  // Verify that MCU-PERIPHERALS layer has initialized GPIO
  // CONTROL → MCU-PERIPHERALS (query only)
  if (!mcu_gpio_is_initialized()) {
    return false;  // GPIO not initialized by MCU-PERIPHERALS layer
  }

  // Initialize button driver (DRIVER layer)
  // This also initializes debounce logic and event buffer in the driver
  if (!button_driver_init()) {
    return false;  // Failed to initialize button driver
  }

  // LEDs should already be OFF (initialized by mcu_peripheral_init)
  // But we can explicitly ensure they are off here using logical IDs
  hal_gpio_clear_by_id(GPIO_ID_STATUS_LED);
  hal_gpio_clear_by_id(GPIO_ID_ERROR_LED);

  leds_initialized = true;
  return true;
}

/**
 * @brief Set LED state
 *
 * @param led_id LED identifier (0=STATUS, 1=ERROR)
 * @param state LED state (true=ON, false=OFF)
 */
void hmi_control_set_led(uint8_t led_id, bool state)
{
  if (!leds_initialized) {
    return;
  }

  // Control LEDs via MCU-PERIPHERALS (CONTROL → MCU-PERIPHERALS)
  // Uses logical GPIO ID - no knowledge of physical PORT/PIN
  switch (led_id) {
  case 0:  // STATUS LED
    if (state) {
      hal_gpio_set_by_id(GPIO_ID_STATUS_LED);
    } else {
      hal_gpio_clear_by_id(GPIO_ID_STATUS_LED);
    }
    break;
  case 1:  // ERROR LED
    if (state) {
      hal_gpio_set_by_id(GPIO_ID_ERROR_LED);
    } else {
      hal_gpio_clear_by_id(GPIO_ID_ERROR_LED);
    }
    break;
  default:
    break;
  }
}

/**
 * @brief Toggle LED state
 *
 * @param led_id LED identifier (0=STATUS, 1=ERROR)
 */
void hmi_control_toggle_led(uint8_t led_id)
{
  if (!leds_initialized) {
    return;
  }

  // Toggle via MCU-PERIPHERALS (CONTROL → MCU-PERIPHERALS)
  // Uses logical GPIO ID - no knowledge of physical PORT/PIN
  switch (led_id) {
  case 0:  // STATUS LED
    hal_gpio_toggle_by_id(GPIO_ID_STATUS_LED);
    break;
  case 1:  // ERROR LED
    hal_gpio_toggle_by_id(GPIO_ID_ERROR_LED);
    break;
  default:
    break;
  }
}

/**
 * @brief Process HMI control update
 *
 * This can be called periodically to update button states.
 * In a real system, this might be called from a timer interrupt.
 */
void hmi_control_update(void)
{
  // Could implement periodic tasks here:
  // - LED blink patterns
  // - Button long-press detection
  // - LED PWM for brightness control
  // etc.

  // For now, just a placeholder
}

/******************************************************************************
 * BUTTON EVENT FUNCTIONS (New Interrupt-based API)
 *****************************************************************************/

/**
 * @brief Get next button event from event buffer
 *
 * This is the new event-based interface. Instead of polling buttons,
 * the application reads events that were captured by interrupts.
 *
 * @param event Pointer to store the event
 * @return true if event retrieved, false if no events pending
 */
bool hmi_control_get_button_event(button_event_t* event)
{
  if (event == NULL) {
    return false;
  }

  // Read event from DRIVER layer buffer
  return button_event_pop(event);
}

/**
 * @brief Check if there are pending button events
 *
 * @return true if events are pending, false otherwise
 */
bool hmi_control_has_pending_events(void)
{
  return button_event_has_pending();
}
