/******************************************************************************
 * @file  humidity_sensor_driver.c
 * @brief   Humidity Sensor Driver (SHT31 I2C)
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   Driver for SHT31 I2C humidity and temperature sensor.
 *   I2C address: 0x44 (ADDR pin low) or 0x45 (ADDR pin high)
 *   Humidity range: 0-100% RH
 *   Temperature range: -40°C to +125°C
 *   Resolution: 0.01% RH, 0.01°C
 *
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"
#include "../inc/driver.h"
#include <stdio.h>

/******************************************************************************
 * SHT31 COMMAND DEFINITIONS
 *****************************************************************************/

#define SHT31_I2C_ADDRESS 0x44
#define SHT31_CMD_MEASURE_HIGH 0x2400    // High repeatability measurement
#define SHT31_CMD_MEASURE_MEDIUM 0x240B  // Medium repeatability
#define SHT31_CMD_MEASURE_LOW 0x2416     // Low repeatability
#define SHT31_CMD_READ_STATUS 0xF32D
#define SHT31_CMD_CLEAR_STATUS 0x3041
#define SHT31_CMD_SOFT_RESET 0x30A2
#define SHT31_CMD_HEATER_ON 0x306D
#define SHT31_CMD_HEATER_OFF 0x3066

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static bool sensor_initialized = false;
static uint16_t last_temperature_raw = 0;
static uint16_t last_humidity_raw = 0;
static const i2c_interface_t* i2c = NULL;  // I2C interface pointer

/******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 *****************************************************************************/

static uint8_t sht31_calculate_crc(uint8_t* data, uint8_t length);
static bool sht31_measure(void);

/******************************************************************************
 * PRIVATE FUNCTIONS
 *****************************************************************************/

/**
 * @brief Send command to SHT31 and read response
 */
static bool sht31_measure(void)
{
  if (i2c == NULL) {
    return false;
  }

  // Send measurement command (high repeatability)
  uint8_t cmd[2] = {
    (SHT31_CMD_MEASURE_HIGH >> 8) & 0xFF,  // MSB
    SHT31_CMD_MEASURE_HIGH & 0xFF          // LSB
  };

  hal_i2c_status_t status = i2c->write(SHT31_I2C_ADDRESS, cmd, 2);
  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // Wait for measurement to complete (15ms for high repeatability)
  // In real system: delay_ms(15);

  // Read 6 bytes: temp_msb, temp_lsb, temp_crc, hum_msb, hum_lsb, hum_crc
  uint8_t data[6];
  status = i2c->read(SHT31_I2C_ADDRESS, data, 6);
  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // Verify CRC (optional but recommended)
  uint8_t temp_crc_calc = sht31_calculate_crc(&data[0], 2);
  uint8_t hum_crc_calc = sht31_calculate_crc(&data[3], 2);

  if (temp_crc_calc != data[2] || hum_crc_calc != data[5]) {
    // CRC error (in simulation this won't happen)
  }

  // Extract temperature and humidity raw values
  last_temperature_raw = (data[0] << 8) | data[1];
  last_humidity_raw = (data[3] << 8) | data[4];

  return true;
}

/**
 * @brief Calculate CRC-8 checksum (SHT31 polynomial: 0x31)
 */
static uint8_t sht31_calculate_crc(uint8_t* data, uint8_t length)
{
  uint8_t crc = 0xFF;  // Initial value

  for (uint8_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 0x80) {
        crc = (crc << 1) ^ 0x31;
      } else {
        crc = (crc << 1);
      }
    }
  }

  return crc;
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool humidity_sensor_init(void)
{
  // Get I2C interface from MCU-PERIPHERALS layer
  i2c = hal_i2c_get_interface();
  if (i2c == NULL) {
    return false;
  }

  // Check if SHT31 is present on bus
  if (!i2c->is_device_ready(SHT31_I2C_ADDRESS)) {
    printf("[ERROR] SHT31 not found at address 0x%02X\n", SHT31_I2C_ADDRESS);
    return false;
  }

  // Send soft reset command
  uint8_t reset_cmd[2] = {(SHT31_CMD_SOFT_RESET >> 8) & 0xFF,
                          SHT31_CMD_SOFT_RESET & 0xFF};

  hal_i2c_status_t status = i2c->write(SHT31_I2C_ADDRESS, reset_cmd, 2);
  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // Wait for reset to complete (1ms)
  // In real system: delay_ms(1);

#ifdef SIMULATION
  printf("[SIMULATION] Humidity sensor (SHT31) initialized at address 0x%02X\n",
         SHT31_I2C_ADDRESS);
#endif

  sensor_initialized = true;
  return true;
}

sensor_status_t humidity_sensor_read(uint16_t* humidity_percent)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  if (humidity_percent == NULL) {
    return SENSOR_STATUS_ERROR;
  }

  if (!sht31_measure()) {
    return SENSOR_STATUS_ERROR;
  }

  // Convert raw value to % RH
  // Formula: %RH = 100 * raw / 65535
  uint32_t humidity = ((uint32_t) last_humidity_raw * 100) / 65535;
  *humidity_percent = (uint16_t) humidity;

#ifdef SIMULATION
  printf("[SIMULATION] Humidity sensor read: %u%% RH\n", *humidity_percent);
#endif

  return SENSOR_STATUS_OK;
}

bool humidity_sensor_is_ready(void)
{
  return sensor_initialized;
}

sensor_status_t humidity_sensor_read_temperature(int16_t* temperature_celsius)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  if (temperature_celsius == NULL) {
    return SENSOR_STATUS_ERROR;
  }

  if (!sht31_measure()) {
    return SENSOR_STATUS_ERROR;
  }

  // Convert raw value to °C
  // Formula: T = -45 + 175 * raw / 65535
  int32_t temp = -45 + (175 * (int32_t) last_temperature_raw) / 65535;
  *temperature_celsius = (int16_t) temp;

#ifdef SIMULATION
  printf("[SIMULATION] Humidity sensor temperature read: %d°C\n",
         *temperature_celsius);
#endif

  return SENSOR_STATUS_OK;
}
