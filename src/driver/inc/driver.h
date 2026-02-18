/******************************************************************************
 * @file  driver.h
 * @brief   DRIVER Layer - Public Interface
 *
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   This layer provides drivers for EXTERNAL DEVICES (sensors, actuators).
 *   This header exports all driver functions for upper layers.
 *
 *****************************************************************************/

#ifndef DRIVER_H
#define DRIVER_H

#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 ** BUTTON EVENT SYSTEM
 ******************************************************************************/

// Button event types
typedef enum
{
  BUTTON_EVENT_NONE,
  BUTTON_EVENT_PRESSED,  // Button pressed (0 -> 1)
  BUTTON_EVENT_RELEASED  // Button released (1 -> 0)
} button_event_type_t;

// Button event structure
typedef struct
{
  uint8_t button_id;               // Which button (0, 1, 2, etc.)
  button_event_type_t event_type;  // What happened
  uint8_t previous_state;          // Previous state (0 or 1)
  uint8_t current_state;           // Current state (0 or 1)
  uint32_t timestamp_ms;           // When event occurred (milliseconds)
  bool pending;                    // Event is pending to be read
} button_event_t;

// Button Event Buffer Functions
bool button_event_init(void);
bool button_event_push(uint8_t button_id, button_event_type_t event_type,
                       uint8_t prev_state, uint8_t curr_state,
                       uint32_t timestamp);
bool button_event_pop(button_event_t* event);
bool button_event_peek(button_event_t* event);
bool button_event_has_pending(void);
uint8_t button_event_get_count(void);
void button_event_clear_all(void);

/******************************************************************************
 ** SENSOR DRIVERS - Each sensor has specific IC implementation
 *****************************************************************************/

typedef enum
{
  SENSOR_STATUS_OK,
  SENSOR_STATUS_NOT_READY,
  SENSOR_STATUS_ERROR,
  SENSOR_STATUS_TIMEOUT
} sensor_status_t;

// Temperature Sensor Driver (LM75 I2C sensor)
bool temperature_sensor_init(void);
sensor_status_t temperature_sensor_read(int16_t* temperature_celsius);
bool temperature_sensor_is_ready(void);
sensor_status_t temperature_sensor_set_alert_threshold(int16_t high_temp,
                                                       int16_t low_temp);

// Humidity Sensor Driver (SHT31 I2C sensor)
bool humidity_sensor_init(void);
sensor_status_t humidity_sensor_read(uint16_t* humidity_percent);
bool humidity_sensor_is_ready(void);
sensor_status_t humidity_sensor_read_temperature(
  int16_t* temperature_celsius);  // SHT31 also has temp

// Pressure Sensor Driver (BMP280 I2C/SPI sensor)
bool pressure_sensor_init(void);
sensor_status_t pressure_sensor_read(uint32_t* pressure_pa);
bool pressure_sensor_is_ready(void);
sensor_status_t pressure_sensor_read_altitude(int16_t* altitude_meters);

/******************************************************************************
 * ACTUATOR DRIVER (Logical Actuators)
 *****************************************************************************/

typedef enum
{
  ACTUATOR_LED_STATUS,
  ACTUATOR_LED_ERROR,
  ACTUATOR_FAN,
  ACTUATOR_HEATER,
  ACTUATOR_ALARM
} actuator_id_t;

typedef enum
{
  ACTUATOR_MODE_OUTPUT,
  ACTUATOR_MODE_INPUT,
  ACTUATOR_MODE_INPUT_PULLUP
} actuator_mode_t;

// Actuator Interface structure (function pointers)
typedef struct
{
  /**
   * @brief Initialize actuator
   * @param actuator Logical actuator ID
   * @param mode Actuator mode (input/output)
   * @return true if successful
   */
  bool (*init)(actuator_id_t actuator, actuator_mode_t mode);

  /**
   * @brief Set actuator state
   * @param actuator Logical actuator ID
   * @param state true = ON/HIGH, false = OFF/LOW
   */
  void (*set)(actuator_id_t actuator, bool state);

  /**
   * @brief Get actuator state
   * @param actuator Logical actuator ID
   * @return Current actuator state (true = ON/HIGH, false = OFF/LOW)
   */
  bool (*get)(actuator_id_t actuator);

  /**
   * @brief Toggle actuator state
   * @param actuator Logical actuator ID
   */
  void (*toggle)(actuator_id_t actuator);

  /**
   * @brief Check if actuator is initialized
   * @param actuator Logical actuator ID
   * @return true if initialized
   */
  bool (*is_initialized)(actuator_id_t actuator);

} actuator_interface_t;

// Get actuator interface (singleton)
const actuator_interface_t* actuator_driver_get_interface(void);

/******************************************************************************
 * BUTTON DRIVER (HMI Input with Event Buffer)
 ******************************************************************************/

// Button driver initialization
bool button_driver_init(void);

/******************************************************************************
 * UART DRIVER
 *****************************************************************************/

#define UART_RX_BUFFER_SIZE 128
#define UART_TX_BUFFER_SIZE 128

typedef enum
{
  UART_BAUDRATE_9600,
  UART_BAUDRATE_115200
} uart_baudrate_t;

typedef void (*uart_rx_callback_t)(uint8_t data);

// UART Driver Functions
bool uart_driver_init(uart_baudrate_t baudrate);
bool uart_driver_send_byte(uint8_t data);
uint16_t uart_driver_send(const uint8_t* data, uint16_t length);
uint16_t uart_driver_available(void);
bool uart_driver_read_byte(uint8_t* data);
void uart_driver_register_rx_callback(uart_rx_callback_t callback);

#endif /* DRIVER_H */
