/******************************************************************************
 * @file  app.h
 * @brief   APP Layer - Public Interface
 *
 * @layer   APP (Application Layer)
 *
 * @description
 *   This is the top layer - coordinates all system operations.
 *   This header exports all application functions.
 *
 *****************************************************************************/

#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * APP MANAGER
 *****************************************************************************/

typedef enum
{
  APP_STATE_INIT,
  APP_STATE_IDLE,
  APP_STATE_RUNNING,
  APP_STATE_ERROR
} app_state_t;

// App Manager Functions
bool app_manager_init(void);
void app_manager_run(void);
app_state_t app_manager_get_state(void);

/******************************************************************************
 * APP COOLING - Temperature & PWM Management
 *****************************************************************************/

typedef struct
{
  int16_t current_temp;  // Current temperature (tenths of °C)
  int16_t target_temp;   // Target temperature
  uint8_t pwm_duty;      // PWM duty cycle (0-100%)
  bool cooling_active;   // Cooling active flag
} app_cooling_status_t;

// Cooling Functions
bool app_cooling_init(void);
void app_cooling_run(void);
void app_cooling_set_target(int16_t target_temp);
bool app_cooling_get_status(app_cooling_status_t* status);
uint8_t app_cooling_get_pwm_duty(void);
bool app_cooling_is_active(void);

/******************************************************************************
 * APP HMI - Human Machine Interface (Buttons & LEDs)
 *****************************************************************************/

typedef struct
{
  bool system_running;      // System running state
  bool status_led_on;       // Status LED state
  bool error_led_on;        // Error LED state
  uint32_t button_presses;  // Button press counter
} app_hmi_status_t;

// HMI Functions
bool app_hmi_init(void);
void app_hmi_run(void);
bool app_hmi_get_status(app_hmi_status_t* status);
bool app_hmi_is_running(void);
void app_hmi_set_led_status(bool status_on, bool error_on);

/******************************************************************************
 * APP MSG - USB Message Processing
 *****************************************************************************/

typedef struct
{
  uint32_t messages_received;   // Total messages received
  uint32_t messages_processed;  // Total messages processed
  uint8_t last_msg_type;        // Last message type
} app_msg_status_t;

// Message Functions
bool app_msg_init(void);
void app_msg_run(void);
bool app_msg_get_status(app_msg_status_t* status);
uint32_t app_msg_get_received_count(void);
uint32_t app_msg_get_processed_count(void);

#endif /* APP_H */
