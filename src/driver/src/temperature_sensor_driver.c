/******************************************************************************
 * @file  temperature_sensor_driver.c
 * @brief   Temperature Sensor Driver (LM75 I2C)
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   Driver for LM75 I2C temperature sensor.
 *   I2C address: 0x48 (default)
 *   Temperature range: -55°C to +125°C
 *   Resolution: 0.5°C
 *
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"
#include "../inc/driver.h"
#include <stdio.h>

/******************************************************************************
 * LM75 REGISTER DEFINITIONS
 *****************************************************************************/

#define LM75_I2C_ADDRESS 0x48
#define LM75_REG_TEMP 0x00
#define LM75_REG_CONFIG 0x01
#define LM75_REG_THYST 0x02
#define LM75_REG_TOS 0x03

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static bool sensor_initialized = false;
static const i2c_interface_t* i2c = NULL;  // I2C interface pointer

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static bool lm75_read_register(uint8_t reg, uint16_t* value);
static bool lm75_write_register(uint8_t reg, uint16_t value);

/******************************************************************************
 * PRIVATE FUNCTIONS
 *****************************************************************************/

/**
 * @brief Read register from LM75 via I2C
 *
 * In real project: use hal_i2c_read()
 */
static bool lm75_read_register(uint8_t reg, uint16_t* value)
{
  if (i2c == NULL || value == NULL) {
    return false;
  }

  uint8_t data[2];
  hal_i2c_status_t status = i2c->write_read(LM75_I2C_ADDRESS, reg, data, 2);

  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // LM75 sends MSB first
  *value = (data[0] << 8) | data[1];
  return true;
}

/**
 * @brief Write register to LM75 via I2C
 */
static bool lm75_write_register(uint8_t reg, uint16_t value)
{
  if (i2c == NULL) {
    return false;
  }

  uint8_t data[3] = {
    reg,
    (value >> 8) & 0xFF,  // MSB
    value & 0xFF          // LSB
  };

  hal_i2c_status_t status = i2c->write(LM75_I2C_ADDRESS, data, 3);
  return (status == HAL_I2C_STATUS_OK);
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool temperature_sensor_init(void)
{
  // Get I2C interface from MCU-PERIPHERALS layer
  i2c = hal_i2c_get_interface();
  if (i2c == NULL) {
    return false;
  }

  // Check if LM75 is present on bus
  if (!i2c->is_device_ready(LM75_I2C_ADDRESS)) {
    printf("[ERROR] LM75 not found at address 0x%02X\n", LM75_I2C_ADDRESS);
    return false;
  }

  // Configure LM75 (normal operation mode)
  uint16_t config = 0x00;
  if (!lm75_write_register(LM75_REG_CONFIG, config)) {
    return false;
  }

#ifdef SIMULATION
  printf("[SIMULATION] Temperature sensor (LM75) initialized at address "
         "0x%02X\n",
         LM75_I2C_ADDRESS);
#endif

  sensor_initialized = true;
  return true;
}

sensor_status_t temperature_sensor_read(int16_t* temperature_celsius)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  if (temperature_celsius == NULL) {
    return SENSOR_STATUS_ERROR;
  }

  uint16_t raw_value;
  if (!lm75_read_register(LM75_REG_TEMP, &raw_value)) {
    return SENSOR_STATUS_ERROR;
  }

  // LM75 temperature format: 11-bit in 16-bit register
  // Bit 15: sign, Bits 14-5: integer part, Bits 4-0: fractional (0.5°C
  // resolution)
  int16_t temp = (int16_t) (raw_value >> 5);  // Extract 11-bit value

  // If negative (bit 10 is sign bit in 11-bit format)
  if (temp & 0x0400) {
    temp |= 0xF800;  // Sign extend to 16-bit
  }

  // Convert to Celsius (0.5°C per LSB)
  *temperature_celsius = temp / 2;

#ifdef SIMULATION
  printf("[SIMULATION] Temperature sensor read: %d°C\n", *temperature_celsius);
#endif

  return SENSOR_STATUS_OK;
}

bool temperature_sensor_is_ready(void)
{
  return sensor_initialized;
}

sensor_status_t temperature_sensor_set_alert_threshold(int16_t high_temp,
                                                       int16_t low_temp)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  // Convert temperature to LM75 format (0.5°C resolution)
  uint16_t tos_value = (uint16_t) ((high_temp * 2) << 5);
  uint16_t thyst_value = (uint16_t) ((low_temp * 2) << 5);

  if (!lm75_write_register(LM75_REG_TOS, tos_value)) {
    return SENSOR_STATUS_ERROR;
  }

  if (!lm75_write_register(LM75_REG_THYST, thyst_value)) {
    return SENSOR_STATUS_ERROR;
  }

#ifdef SIMULATION
  printf("[SIMULATION] Temperature alert thresholds set: HIGH=%d°C, LOW=%d°C\n",
         high_temp, low_temp);
#endif

  return SENSOR_STATUS_OK;
}
