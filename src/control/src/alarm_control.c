/******************************************************************************
 * @file  alarm_control.c
 * @brief   Alarm control implementation
 * @layer   CONTROL (Control Layer)
 *****************************************************************************/

#include "../../driver/inc/driver.h"  // CONTROL can include DRIVER
#include "../inc/control.h"
#include <string.h>

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static alarm_type_t last_alarm = ALARM_TYPE_NONE;
static bool alarm_initialized = false;

/******************************************************************************
 * ALARM STRINGS
 *****************************************************************************/

static const char* alarm_messages[] = {
  "INFO: No alarm\r\n", "CRITICAL: Over temperature!\r\n",
  "WARNING: Under temperature\r\n", "ERROR: Sensor fault detected\r\n",
  "ERROR: Communication error\r\n"};

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static void send_alarm_notification(alarm_type_t type);

/******************************************************************************
 * PRIVATE FUNCTIONS
 *****************************************************************************/

/**
 * @brief Send alarm message via UART
 */
static void send_alarm_notification(alarm_type_t type)
{
  if (type >= 5) {
    return;
  }

  // Send via UART (CONTROL calling DRIVER)
  const char* message = alarm_messages[type];
  uart_driver_send((const uint8_t*) message, (uint16_t) strlen(message));
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool alarm_control_init(void)
{
  // Initialize UART for notifications (CONTROL calling DRIVER)
  if (!uart_driver_init(UART_BAUDRATE_115200)) {
    return false;
  }

  last_alarm = ALARM_TYPE_NONE;
  alarm_initialized = true;

  return true;
}

alarm_type_t alarm_control_check(int16_t temperature, int16_t temp_min,
                                 int16_t temp_max)
{
  // Alarm detection logic
  if (temperature > temp_max) {
    return ALARM_TYPE_OVER_TEMP;
  } else if (temperature < temp_min) {
    return ALARM_TYPE_UNDER_TEMP;
  }

  return ALARM_TYPE_NONE;
}

bool alarm_control_trigger(alarm_type_t type, alarm_severity_t severity)
{
  if (!alarm_initialized) {
    return false;
  }

  // Store last alarm
  last_alarm = type;

  // Send notification (if critical or warning severity)
  if (severity >= ALARM_SEVERITY_WARNING) {
    send_alarm_notification(type);
  }

  return true;
}

void alarm_control_clear_all(void)
{
  last_alarm = ALARM_TYPE_NONE;
}

alarm_type_t alarm_control_get_last(void)
{
  return last_alarm;
}
