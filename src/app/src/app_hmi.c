/******************************************************************************
 * @file  app_hmi.c
 * @brief   APP Layer - Human Machine Interface Module
 *
 * @layer   APP (Application Layer)
 *
 * @description
 *   Manages buttons and LEDs for user interaction.
 *   Handles button press detection, LED status indication.
 *
 *****************************************************************************/

#include "../../control/inc/control.h"  // APP can include CONTROL
#include "../inc/app.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/******************************************************************************
 * Private Data
 *****************************************************************************/

typedef struct
{
  uint32_t button_press_count;
  uint32_t led_blink_counter;
  bool status_led_state;
  bool error_led_state;
  bool system_running;
} hmi_context_t;

static hmi_context_t hmi_ctx = {.button_press_count = 0,
                                .led_blink_counter = 0,
                                .status_led_state = false,
                                .error_led_state = false,
                                .system_running = false};

// LED blink patterns
#define LED_BLINK_PERIOD_SLOW 1000  // ms
#define LED_BLINK_PERIOD_FAST 250   // ms
#define BUTTON_DEBOUNCE_MS 50       // ms

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static void process_button_event(const button_event_t* event);
static void update_led_blink(void);

/******************************************************************************
 * Private Functions
 *****************************************************************************/

/**
 * @brief Process button event
 *
 * Process events from the event buffer captured by GPIO interrupts.
 */
static void process_button_event(const button_event_t* event)
{
  if (event == NULL || !event->pending) {
    return;
  }

  // Handle different button events
  switch (event->button_id) {
  case 0:  // START button
    if (event->event_type == BUTTON_EVENT_PRESSED) {
      // START button pressed
      hmi_ctx.system_running = true;
      hmi_control_set_led(0, true);  // STATUS LED ON
    }
    break;

  case 1:  // STOP button
    if (event->event_type == BUTTON_EVENT_PRESSED) {
      // STOP button pressed
      hmi_ctx.system_running = false;
      hmi_control_set_led(0, false);  // STATUS LED OFF

      // Clear alarms
      alarm_control_clear_all();
    }
    break;

  case 2:  // MODE button
    if (event->event_type == BUTTON_EVENT_PRESSED) {
      // MODE button pressed - toggle LED status
      hmi_control_toggle_led(0);
      actuator_control_toggle_led_status();
    }
    break;

  default:
    break;
  }

  // Update button press counter
  if (event->button_id < 3) {
    hmi_ctx.button_press_count++;
  }
}

/**
 * @brief Update LED blink pattern
 */
static void update_led_blink(void)
{
  hmi_ctx.led_blink_counter++;

  // Blink status LED when system is running
  if (hmi_ctx.system_running) {
    if ((hmi_ctx.led_blink_counter % 10) == 0) {
      hmi_ctx.status_led_state = !hmi_ctx.status_led_state;

      // Control LED via CONTROL layer
      hmi_control_set_led(0, hmi_ctx.status_led_state);  // 0 = STATUS LED
    }
  }

  // Error LED solid when alarm present
  alarm_type_t alarm = alarm_control_get_last();
  if (alarm != ALARM_TYPE_NONE) {
    hmi_ctx.error_led_state = true;
    hmi_control_set_led(1, true);  // 1 = ERROR LED
  } else {
    hmi_ctx.error_led_state = false;
    hmi_control_set_led(1, false);
  }
}

/******************************************************************************
 * Public Functions
 *****************************************************************************/

/**
 * @brief Initialize HMI module
 */
bool app_hmi_init(void)
{
  // Initialize HMI control (CONTROL layer)
  // This will initialize GPIO drivers for buttons and LEDs
  if (!hmi_control_init()) {
    return false;
  }

  // Turn off all LEDs initially via CONTROL
  hmi_control_set_led(0, false);  // STATUS LED
  hmi_control_set_led(1, false);  // ERROR LED

  hmi_ctx.button_press_count = 0;
  hmi_ctx.led_blink_counter = 0;
  hmi_ctx.system_running = false;

  return true;
}

/**
 * @brief Run HMI update cycle
 */
void app_hmi_run(void)
{
  // Process all pending button events from the interrupt-driven buffer
  button_event_t event;
  while (hmi_control_get_button_event(&event)) {
    process_button_event(&event);
  }

  // Update LED patterns
  update_led_blink();
}

/**
 * @brief Get HMI status
 */
bool app_hmi_get_status(app_hmi_status_t* status)
{
  if (status == NULL) {
    return false;
  }

  status->system_running = hmi_ctx.system_running;
  status->status_led_on = hmi_ctx.status_led_state;
  status->error_led_on = hmi_ctx.error_led_state;
  status->button_presses = hmi_ctx.button_press_count;

  return true;
}

/**
 * @brief Check if system is running
 */
bool app_hmi_is_running(void)
{
  return hmi_ctx.system_running;
}

/**
 * @brief Force LED state (for testing)
 */
void app_hmi_set_led_status(bool status_on, bool error_on)
{
  hmi_ctx.status_led_state = status_on;
  hmi_ctx.error_led_state = error_on;

  // Update via CONTROL layer
  hmi_control_set_led(0, status_on);  // STATUS LED
  hmi_control_set_led(1, error_on);   // ERROR LED
}
