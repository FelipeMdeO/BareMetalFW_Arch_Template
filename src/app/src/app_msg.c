/******************************************************************************
 * @file  app_msg.c
 * @brief   APP Layer - USB Message Processing Module
 *
 * @layer   APP (Application Layer)
 *
 * @description
 *   Reads data from USB and processes commands/messages.
 *   Handles communication protocol parsing and command dispatch.
 *
 *****************************************************************************/

#include "../../control/inc/control.h"  // APP can include CONTROL
#include "../inc/app.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/******************************************************************************
 * Private Data
 *****************************************************************************/

#define MSG_BUFFER_SIZE 128
#define MSG_MAX_ARGS 10

typedef enum
{
  MSG_TYPE_NONE,
  MSG_TYPE_SET_TEMP,       // Set temperature setpoint
  MSG_TYPE_GET_STATUS,     // Get system status
  MSG_TYPE_SET_MODE,       // Set control mode
  MSG_TYPE_TRIGGER_ALARM,  // Trigger alarm (test)
  MSG_TYPE_CLEAR_ALARM     // Clear alarms
} msg_type_t;

typedef struct
{
  uint8_t rx_buffer[MSG_BUFFER_SIZE];
  uint16_t rx_index;
  uint32_t msg_received_count;
  uint32_t msg_processed_count;
  msg_type_t last_msg_type;
  bool new_message_flag;
} msg_context_t;

static msg_context_t msg_ctx = {.rx_index = 0,
                                .msg_received_count = 0,
                                .msg_processed_count = 0,
                                .last_msg_type = MSG_TYPE_NONE,
                                .new_message_flag = false};

// Simple protocol: "CMD:ARG\n"
// Examples:
//   "SET_TEMP:220\n"  -> Set temperature to 22.0°C
//   "GET_STATUS\n"  -> Get system status
//   "SET_MODE:2\n"  -> Set mode to AUTO

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static msg_type_t parse_message(const uint8_t* buffer, uint16_t length,
                                int16_t* arg);
static void process_message(msg_type_t msg_type, int16_t arg);
static uint16_t receive_usb_data_mock(uint8_t* buffer, uint16_t max_length);

/******************************************************************************
 * Private Functions
 *****************************************************************************/

/**
 * @brief Parse received message
 */
static msg_type_t parse_message(const uint8_t* buffer, uint16_t length,
                                int16_t* arg)
{
  if (length == 0 || buffer == NULL) {
    return MSG_TYPE_NONE;
  }

  // Simple string comparison (mock implementation)
  if (strncmp((const char*) buffer, "SET_TEMP:", 9) == 0) {
    // Parse temperature argument
    *arg = (int16_t) atoi((const char*) &buffer[9]);
    return MSG_TYPE_SET_TEMP;
  } else if (strncmp((const char*) buffer, "GET_STATUS", 10) == 0) {
    return MSG_TYPE_GET_STATUS;
  } else if (strncmp((const char*) buffer, "SET_MODE:", 9) == 0) {
    // Parse mode argument
    *arg = (int16_t) atoi((const char*) &buffer[9]);
    return MSG_TYPE_SET_MODE;
  } else if (strncmp((const char*) buffer, "TRIGGER_ALARM", 13) == 0) {
    return MSG_TYPE_TRIGGER_ALARM;
  } else if (strncmp((const char*) buffer, "CLEAR_ALARM", 11) == 0) {
    return MSG_TYPE_CLEAR_ALARM;
  }

  return MSG_TYPE_NONE;
}

/**
 * @brief Process parsed message
 */
static void process_message(msg_type_t msg_type, int16_t arg)
{
  switch (msg_type) {
  case MSG_TYPE_SET_TEMP:
    // Set temperature via CONTROL layer
    temperature_control_set_setpoint(arg);

    // Send response via CONTROL → DRIVER → HAL
    // (Simplified: in real system would use UART driver)
    break;

  case MSG_TYPE_GET_STATUS: {
    // Get status from CONTROL layer
    temp_control_status_t status;
    if (temperature_control_get_status(&status)) {
      // Format and send response
      // (Simplified mock)
    }
    break;
  }

  case MSG_TYPE_SET_MODE:
    // Set control mode via CONTROL layer
    if (arg >= 0 && arg <= 3) {
      temperature_control_set_mode((temp_control_mode_t) arg);
    }
    break;

  case MSG_TYPE_TRIGGER_ALARM:
    // Trigger test alarm via CONTROL layer
    alarm_control_trigger(ALARM_TYPE_SENSOR_FAULT, ALARM_SEVERITY_WARNING);
    break;

  case MSG_TYPE_CLEAR_ALARM:
    // Clear all alarms via CONTROL layer
    alarm_control_clear_all();
    break;

  default:
    // Unknown message
    break;
  }

  msg_ctx.msg_processed_count++;
}

/**
 * @brief Simulate USB data reception (mock)
 */
static uint16_t receive_usb_data_mock(uint8_t* buffer, uint16_t max_length)
{
  // Mock: Simulate receiving "SET_TEMP:250\n" every 100 calls
  static uint32_t call_count = 0;
  call_count++;

  if ((call_count % 100) == 0) {
    const char* mock_msg = "SET_TEMP:250\n";
    uint16_t len = strlen(mock_msg);
    if (len <= max_length) {
      memcpy(buffer, mock_msg, len);
      return len;
    }
  }

  return 0;  // No data
}

/******************************************************************************
 * Public Functions
 *****************************************************************************/

/**
 * @brief Initialize message processing module
 */
bool app_msg_init(void)
{
  // Initialize alarm control (CONTROL layer)
  if (!alarm_control_init()) {
    return false;
  }

  msg_ctx.rx_index = 0;
  msg_ctx.msg_received_count = 0;
  msg_ctx.msg_processed_count = 0;
  msg_ctx.new_message_flag = false;

  memset(msg_ctx.rx_buffer, 0, MSG_BUFFER_SIZE);

  return true;
}

/**
 * @brief Run message processing cycle
 */
void app_msg_run(void)
{
  uint8_t temp_buffer[64];

  // Read USB data (mock - in real system: CONTROL → DRIVER → HAL)
  uint16_t bytes_received =
    receive_usb_data_mock(temp_buffer, sizeof(temp_buffer));

  if (bytes_received > 0) {
    // Copy to receive buffer
    for (uint16_t i = 0; i < bytes_received; i++) {
      if (msg_ctx.rx_index < MSG_BUFFER_SIZE - 1) {
        msg_ctx.rx_buffer[msg_ctx.rx_index++] = temp_buffer[i];

        // Check for message terminator '\n'
        if (temp_buffer[i] == '\n') {
          msg_ctx.rx_buffer[msg_ctx.rx_index] = '\0';
          msg_ctx.new_message_flag = true;
          msg_ctx.msg_received_count++;
          break;
        }
      } else {
        // Buffer overflow - reset
        msg_ctx.rx_index = 0;
      }
    }
  }

  // Process complete message
  if (msg_ctx.new_message_flag) {
    int16_t arg = 0;
    msg_type_t msg_type =
      parse_message(msg_ctx.rx_buffer, msg_ctx.rx_index, &arg);

    if (msg_type != MSG_TYPE_NONE) {
      msg_ctx.last_msg_type = msg_type;
      process_message(msg_type, arg);
    }

    // Reset for next message
    msg_ctx.rx_index = 0;
    msg_ctx.new_message_flag = false;
    memset(msg_ctx.rx_buffer, 0, MSG_BUFFER_SIZE);
  }
}

/**
 * @brief Get message processing status
 */
bool app_msg_get_status(app_msg_status_t* status)
{
  if (status == NULL) {
    return false;
  }

  status->messages_received = msg_ctx.msg_received_count;
  status->messages_processed = msg_ctx.msg_processed_count;
  status->last_msg_type = (uint8_t) msg_ctx.last_msg_type;

  return true;
}

/**
 * @brief Get message statistics
 */
uint32_t app_msg_get_received_count(void)
{
  return msg_ctx.msg_received_count;
}

uint32_t app_msg_get_processed_count(void)
{
  return msg_ctx.msg_processed_count;
}
