/******************************************************************************
 * @file  button_driver.c
 * @brief   DRIVER Layer - Button Driver with Event Buffer
 *
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   Driver for GPIO buttons (HMI inputs).
 *   Manages button interrupts, debounce logic, and circular event buffer.
 *
 *****************************************************************************/

#include "../inc/driver.h"
#include "../../mcu-peripherals/inc/mcu_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/******************************************************************************
 * BUTTON EVENT BUFFER - Circular Buffer
 *****************************************************************************/

#define BUTTON_EVENT_BUFFER_SIZE 16  // Must be power of 2 for efficiency

typedef struct
{
  button_event_t buffer[BUTTON_EVENT_BUFFER_SIZE];
  volatile uint8_t head;   // Write index (updated by ISR)
  volatile uint8_t tail;   // Read index (updated by app)
  volatile uint8_t count;  // Number of events in buffer
  bool initialized;
} button_event_buffer_t;

static button_event_buffer_t event_buffer = {
  .head = 0, .tail = 0, .count = 0, .initialized = false};

/******************************************************************************
 * BUTTON DEBOUNCE LOGIC
 *****************************************************************************/

#define DEBOUNCE_THRESHOLD 3  // Button must be stable for 3 reads
#define BUTTON_COUNT 3        // START, STOP, MODE

typedef struct
{
  bool current_state;        // Current debounced state
  bool raw_state;            // Raw GPIO state
  uint8_t stable_count;      // Consecutive stable reads
  bool previous_state;       // Previous debounced state (for edge detection)
  uint32_t last_event_time;  // Timestamp of last event (for debounce)
} button_debounce_t;

static button_debounce_t button_states[BUTTON_COUNT];

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static bool button_event_push_internal(uint8_t button_id,
                                       button_event_type_t event_type,
                                       uint8_t prev_state, uint8_t curr_state,
                                       uint32_t timestamp);
static bool debounce_and_check_event(uint8_t button_id, bool raw_state);
static void button_gpio_isr_callback(gpio_id_t gpio_id, bool pin_state);

/******************************************************************************
 * PRIVATE FUNCTIONS - Event Buffer
 *****************************************************************************/

/**
 * @brief Push new event to buffer (called by ISR)
 *
 * This function is ISR-safe and can be called from interrupt context.
 * Uses circular buffer with overwrite protection.
 *
 * @param button_id     Button identifier (0, 1, 2, etc.)
 * @param event_type    Type of event (pressed, released)
 * @param prev_state    Previous button state (0 or 1)
 * @param curr_state    Current button state (0 or 1)
 * @param timestamp     Event timestamp in milliseconds
 * @return true if event added, false if buffer full
 */
static bool button_event_push_internal(uint8_t button_id,
                                       button_event_type_t event_type,
                                       uint8_t prev_state, uint8_t curr_state,
                                       uint32_t timestamp)
{
  if (!event_buffer.initialized) {
    return false;
  }

  // Check if buffer is full
  if (event_buffer.count >= BUTTON_EVENT_BUFFER_SIZE) {
    return false;  // Buffer full, drop event
  }

  // Add event to buffer
  button_event_t* event = &event_buffer.buffer[event_buffer.head];
  event->button_id = button_id;
  event->event_type = event_type;
  event->previous_state = prev_state;
  event->current_state = curr_state;
  event->timestamp_ms = timestamp;
  event->pending = true;

  // Update head pointer (circular)
  event_buffer.head = (event_buffer.head + 1) % BUTTON_EVENT_BUFFER_SIZE;
  event_buffer.count++;

  return true;
}

/******************************************************************************
 * PRIVATE FUNCTIONS - Debounce Logic
 *****************************************************************************/

/**
 * @brief Apply debounce algorithm
 *
 * @param button_id Button identifier
 * @param raw_state Raw button state from GPIO
 * @return true if state is stable and changed
 */
static bool debounce_and_check_event(uint8_t button_id, bool raw_state)
{
  if (button_id >= BUTTON_COUNT) {
    return false;
  }

  button_debounce_t* btn = &button_states[button_id];

  if (raw_state == btn->raw_state) {
    // Reading is same as previous - increment stable counter
    if (btn->stable_count < DEBOUNCE_THRESHOLD) {
      btn->stable_count++;
    }

    // If stable for enough time, check if state changed
    if (btn->stable_count >= DEBOUNCE_THRESHOLD) {
      if (btn->current_state != raw_state) {
        btn->current_state = raw_state;
        return true;  // State changed and is stable
      }
    }
  } else {
    // Reading changed - reset counter
    btn->raw_state = raw_state;
    btn->stable_count = 0;
  }

  return false;  // No stable state change
}

/******************************************************************************
 * BUTTON GPIO ISR CALLBACK
 * Called by MCU-PERIPHERALS layer when button interrupt occurs
 *****************************************************************************/

/**
 * @brief GPIO interrupt callback for buttons
 *
 * This function is called from ISR context when a button state changes.
 * Applies debounce logic and pushes events into the button event buffer.
 *
 * @param gpio_id  GPIO ID that triggered interrupt
 * @param pin_state Current pin state (true = pressed, false = released)
 */
static void button_gpio_isr_callback(gpio_id_t gpio_id, bool pin_state)
{
  // Determine button ID from GPIO ID
  uint8_t button_id = 0;
  if (gpio_id == GPIO_ID_BUTTON_START) {
    button_id = 0;
  } else if (gpio_id == GPIO_ID_BUTTON_STOP) {
    button_id = 1;
  } else if (gpio_id == GPIO_ID_BUTTON_MODE) {
    button_id = 2;
  } else {
    return;  // Unknown button
  }

  // Apply debounce - only process if state is stable
  if (!debounce_and_check_event(button_id, pin_state)) {
    return;  // Not stable yet or no change
  }

  // Get previous state
  bool prev_state = button_states[button_id].previous_state;
  button_states[button_id].previous_state = pin_state;

  // Determine event type
  button_event_type_t event_type =
    pin_state ? BUTTON_EVENT_PRESSED : BUTTON_EVENT_RELEASED;

  // Get timestamp
  uint32_t timestamp = hal_get_system_time_ms();
  button_states[button_id].last_event_time = timestamp;

  // Push event to buffer
  if (!button_event_push_internal(button_id, event_type, prev_state, pin_state,
                                  timestamp)) {
#ifdef SIMULATION
    printf("[WARNING] Button event buffer full! Event dropped.\n");
#endif
  }
}

/******************************************************************************
 * PUBLIC FUNCTIONS - Event Buffer API
 *****************************************************************************/

/**
 * @brief Initialize button event system
 */
bool button_event_init(void)
{
  event_buffer.head = 0;
  event_buffer.tail = 0;
  event_buffer.count = 0;
  event_buffer.initialized = true;

  // Clear all events
  memset(event_buffer.buffer, 0, sizeof(event_buffer.buffer));

  return true;
}

/**
 * @brief Pop event from buffer (consume)
 *
 * Removes the oldest event from the buffer and returns it.
 *
 * @param event Pointer to store the event
 * @return true if event retrieved, false if buffer empty
 */
bool button_event_pop(button_event_t* event)
{
  if (event == NULL || !event_buffer.initialized) {
    return false;
  }

  // Check if buffer is empty
  if (event_buffer.count == 0) {
    return false;
  }

  // Get event from buffer
  *event = event_buffer.buffer[event_buffer.tail];

  // Update tail pointer (circular)
  event_buffer.tail = (event_buffer.tail + 1) % BUTTON_EVENT_BUFFER_SIZE;
  event_buffer.count--;

  return true;
}

/**
 * @brief Peek at next event without removing it
 *
 * @param event Pointer to store the event
 * @return true if event available, false if buffer empty
 */
bool button_event_peek(button_event_t* event)
{
  if (event == NULL || !event_buffer.initialized) {
    return false;
  }

  if (event_buffer.count == 0) {
    return false;
  }

  *event = event_buffer.buffer[event_buffer.tail];
  return true;
}

/**
 * @brief Check if there are pending events
 *
 * @return true if events available, false otherwise
 */
bool button_event_has_pending(void)
{
  return (event_buffer.count > 0);
}

/**
 * @brief Get number of pending events
 *
 * @return Number of events in buffer
 */
uint8_t button_event_get_count(void)
{
  return event_buffer.count;
}

/**
 * @brief Clear all events from buffer
 */
void button_event_clear_all(void)
{
  event_buffer.head = 0;
  event_buffer.tail = 0;
  event_buffer.count = 0;
  memset(event_buffer.buffer, 0, sizeof(event_buffer.buffer));
}

/******************************************************************************
 * PUBLIC FUNCTIONS - Button Driver API
 *****************************************************************************/

/**
 * @brief Initialize button driver
 *
 * This sets up GPIO interrupts for buttons so events are captured
 * automatically without polling. Also initializes debounce states
 * and event buffer.
 *
 * @return true if success, false otherwise
 */
bool button_driver_init(void)
{
  // Initialize button debounce states
  for (int i = 0; i < BUTTON_COUNT; i++) {
    button_states[i].current_state = false;
    button_states[i].raw_state = false;
    button_states[i].stable_count = 0;
    button_states[i].previous_state = false;
    button_states[i].last_event_time = 0;
  }

  // Initialize button event buffer
  if (!button_event_init()) {
    return false;
  }

  // Enable interrupts for each button (detect both edges)
  if (!hal_gpio_enable_interrupt(GPIO_ID_BUTTON_START, HAL_GPIO_IRQ_BOTH,
                                 button_gpio_isr_callback)) {
    return false;
  }

  if (!hal_gpio_enable_interrupt(GPIO_ID_BUTTON_STOP, HAL_GPIO_IRQ_BOTH,
                                 button_gpio_isr_callback)) {
    return false;
  }

  if (!hal_gpio_enable_interrupt(GPIO_ID_BUTTON_MODE, HAL_GPIO_IRQ_BOTH,
                                 button_gpio_isr_callback)) {
    return false;
  }

  return true;
}
