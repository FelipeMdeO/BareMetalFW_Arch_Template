/******************************************************************************
 * @file  control.h
 * @brief   CONTROL Layer - Public Interface
 *
 * @layer   CONTROL (Control/Business Logic Layer)
 *
 * @description
 *   This layer implements business logic and control algorithms.
 *   This header exports all control functions for the APP layer.
 *
 *****************************************************************************/

#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>
// Include DRIVER types for button events
#include "../../driver/inc/driver.h"
/******************************************************************************
 * BOARD INITIALIZATION
 *****************************************************************************/

/**
 * @brief Initialize board hardware and peripherals
 *
 * This function initializes all MCU peripherals and board-level hardware.
 * Should be called once at system startup before any other operations.
 *
 * @return true if initialization successful, false otherwise
 */
bool board_init(void);

/******************************************************************************
 * TEMPERATURE CONTROL
 *****************************************************************************/

typedef enum
{
  TEMP_CONTROL_MODE_OFF,
  TEMP_CONTROL_MODE_COOLING,  // Cooling (fan)
  TEMP_CONTROL_MODE_HEATING,  // Heating
  TEMP_CONTROL_MODE_AUTO      // Automatic
} temp_control_mode_t;

typedef struct
{
  int16_t current_temp;      // Current temperature (tenths of °C)
  int16_t setpoint;          // Desired temperature
  temp_control_mode_t mode;  // Operation mode
  bool fan_active;           // Fan on?
  bool heater_active;        // Heater on?
} temp_control_status_t;

// Temperature Control Functions
bool temperature_control_init(void);
void temperature_control_set_setpoint(int16_t setpoint);
void temperature_control_set_mode(temp_control_mode_t mode);
bool temperature_control_update(void);
bool temperature_control_get_status(temp_control_status_t* status);
void temperature_control_apply_outputs(bool fan_enable, bool heater_enable);

/******************************************************************************
 * ALARM CONTROL
 *****************************************************************************/

typedef enum
{
  ALARM_TYPE_NONE,
  ALARM_TYPE_OVER_TEMP,
  ALARM_TYPE_UNDER_TEMP,
  ALARM_TYPE_SENSOR_FAULT,
  ALARM_TYPE_COMMUNICATION_ERROR
} alarm_type_t;

typedef enum
{
  ALARM_SEVERITY_INFO,
  ALARM_SEVERITY_WARNING,
  ALARM_SEVERITY_CRITICAL
} alarm_severity_t;

// Alarm Control Functions
bool alarm_control_init(void);
alarm_type_t alarm_control_check(int16_t temperature, int16_t temp_min,
                                 int16_t temp_max);
bool alarm_control_trigger(alarm_type_t type, alarm_severity_t severity);
void alarm_control_clear_all(void);
alarm_type_t alarm_control_get_last(void);

/******************************************************************************
 * HMI CONTROL (Human Machine Interface)
 ******************************************************************************/

// Button event types are defined in DRIVER layer (driver.h)
// and imported via the #include at the top of this file

// HMI Control Functions
bool hmi_control_init(void);
bool hmi_control_get_button_event(button_event_t* event);
bool hmi_control_has_pending_events(void);
void hmi_control_set_led(uint8_t led_id, bool state);
void hmi_control_toggle_led(uint8_t led_id);

/******************************************************************************
 * ACTUATOR CONTROL
 *****************************************************************************/

// Actuator Control Functions
bool actuator_control_init(void);
void actuator_control_set_fan(bool enable);
void actuator_control_set_heater(bool enable);
void actuator_control_set_led_status(bool enable);
void actuator_control_set_led_error(bool enable);
void actuator_control_toggle_led_status(void);
void actuator_control_toggle_led_error(void);

/******************************************************************************
 * HMI CONTROL - Button Reading & LED Control
 *****************************************************************************/

// HMI Control Functions
bool hmi_control_init(void);
bool hmi_control_read_button(uint8_t btn_id, bool* pressed, bool* rising_edge);
void hmi_control_set_led(uint8_t led_id, bool state);
void hmi_control_toggle_led(uint8_t led_id);
void hmi_control_update(void);

#endif /* CONTROL_H */
