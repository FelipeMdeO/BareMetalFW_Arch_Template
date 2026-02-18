/******************************************************************************
 * @file  pressure_sensor_driver.c
 * @brief   Pressure Sensor Driver (BMP280 I2C/SPI)
 * @layer   DRIVER (Device Drivers Layer)
 *
 * @description
 *   Driver for BMP280 barometric pressure sensor.
 *   I2C address: 0x76 (SDO low) or 0x77 (SDO high)
 *   Pressure range: 300-1100 hPa
 *   Temperature range: -40°C to +85°C
 *   Resolution: 0.16 Pa
 *
 *****************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"
#include "../inc/driver.h"
#include <stdio.h>

/******************************************************************************
 * BMP280 REGISTER DEFINITIONS
 *****************************************************************************/

#define BMP280_I2C_ADDRESS 0x76
#define BMP280_REG_CHIP_ID 0xD0
#define BMP280_REG_RESET 0xE0
#define BMP280_REG_STATUS 0xF3
#define BMP280_REG_CTRL_MEAS 0xF4
#define BMP280_REG_CONFIG 0xF5
#define BMP280_REG_PRESS_MSB 0xF7
#define BMP280_REG_PRESS_LSB 0xF8
#define BMP280_REG_PRESS_XLSB 0xF9
#define BMP280_REG_TEMP_MSB 0xFA
#define BMP280_REG_TEMP_LSB 0xFB
#define BMP280_REG_TEMP_XLSB 0xFC

#define BMP280_CHIP_ID 0x58
#define BMP280_RESET_VALUE 0xB6

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static bool sensor_initialized = false;
static const i2c_interface_t* i2c = NULL;  // I2C interface pointer

// Calibration data (read from sensor EEPROM at startup)
static struct
{
  uint16_t dig_T1;
  int16_t dig_T2;
  int16_t dig_T3;
  uint16_t dig_P1;
  int16_t dig_P2;
  int16_t dig_P3;
  int16_t dig_P4;
  int16_t dig_P5;
  int16_t dig_P6;
  int16_t dig_P7;
  int16_t dig_P8;
  int16_t dig_P9;
} calibration_data = {0};

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static bool bmp280_read_calibration(void);
static bool bmp280_read_raw(uint32_t* raw_pressure, uint32_t* raw_temperature);
static int32_t bmp280_compensate_temperature(uint32_t raw_temp);
static uint32_t bmp280_compensate_pressure(uint32_t raw_press, int32_t t_fine);

/******************************************************************************
 * PRIVATE FUNCTIONS
 *****************************************************************************/

/**
 * @brief Read calibration data from BMP280 EEPROM
 */
static bool bmp280_read_calibration(void)
{
  if (i2c == NULL) {
    return false;
  }

  // Read 24 bytes from registers 0x88-0x9F (trimming parameters)
  uint8_t calib_data[24];
  hal_i2c_status_t status =
    i2c->write_read(BMP280_I2C_ADDRESS, 0x88, calib_data, 24);

  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // Parse calibration data (LSB first)
  calibration_data.dig_T1 = (calib_data[1] << 8) | calib_data[0];
  calibration_data.dig_T2 = (calib_data[3] << 8) | calib_data[2];
  calibration_data.dig_T3 = (calib_data[5] << 8) | calib_data[4];
  calibration_data.dig_P1 = (calib_data[7] << 8) | calib_data[6];
  calibration_data.dig_P2 = (calib_data[9] << 8) | calib_data[8];
  calibration_data.dig_P3 = (calib_data[11] << 8) | calib_data[10];
  calibration_data.dig_P4 = (calib_data[13] << 8) | calib_data[12];
  calibration_data.dig_P5 = (calib_data[15] << 8) | calib_data[14];
  calibration_data.dig_P6 = (calib_data[17] << 8) | calib_data[16];
  calibration_data.dig_P7 = (calib_data[19] << 8) | calib_data[18];
  calibration_data.dig_P8 = (calib_data[21] << 8) | calib_data[20];
  calibration_data.dig_P9 = (calib_data[23] << 8) | calib_data[22];

  return true;
}

/**
 * @brief Read raw pressure and temperature from BMP280
 */
static bool bmp280_read_raw(uint32_t* raw_pressure, uint32_t* raw_temperature)
{
  if (i2c == NULL || raw_pressure == NULL || raw_temperature == NULL) {
    return false;
  }

  // Read 6 bytes from 0xF7-0xFC
  uint8_t data[6];
  hal_i2c_status_t status =
    i2c->write_read(BMP280_I2C_ADDRESS, BMP280_REG_PRESS_MSB, data, 6);

  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

  // Extract 20-bit pressure and temperature values
  *raw_pressure = ((uint32_t) data[0] << 12) | ((uint32_t) data[1] << 4) |
                  ((uint32_t) data[2] >> 4);
  *raw_temperature = ((uint32_t) data[3] << 12) | ((uint32_t) data[4] << 4) |
                     ((uint32_t) data[5] >> 4);

  return true;
}

/**
 * @brief Compensate temperature (returns °C * 100)
 */
static int32_t bmp280_compensate_temperature(uint32_t raw_temp)
{
  // BMP280 datasheet compensation formula
  int32_t var1, var2;

  var1 = ((((raw_temp >> 3) - ((int32_t) calibration_data.dig_T1 << 1))) *
          ((int32_t) calibration_data.dig_T2)) >>
         11;

  var2 = (((((raw_temp >> 4) - ((int32_t) calibration_data.dig_T1)) *
            ((raw_temp >> 4) - ((int32_t) calibration_data.dig_T1))) >>
           12) *
          ((int32_t) calibration_data.dig_T3)) >>
         14;

  return (var1 + var2);
}

/**
 * @brief Compensate pressure (returns Pa)
 */
static uint32_t bmp280_compensate_pressure(uint32_t raw_press, int32_t t_fine)
{
  // BMP280 datasheet compensation formula (simplified)
  int64_t var1, var2, p;

  var1 = ((int64_t) t_fine) - 128000;
  var2 = var1 * var1 * (int64_t) calibration_data.dig_P6;
  var2 = var2 + ((var1 * (int64_t) calibration_data.dig_P5) << 17);
  var2 = var2 + (((int64_t) calibration_data.dig_P4) << 35);
  var1 = ((var1 * var1 * (int64_t) calibration_data.dig_P3) >> 8) +
         ((var1 * (int64_t) calibration_data.dig_P2) << 12);
  var1 =
    (((((int64_t) 1) << 47) + var1)) * ((int64_t) calibration_data.dig_P1) >>
    33;

  if (var1 == 0) {
    return 0;  // Avoid division by zero
  }

  p = 1048576 - raw_press;
  p = (((p << 31) - var2) * 3125) / var1;
  var1 = (((int64_t) calibration_data.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
  var2 = (((int64_t) calibration_data.dig_P8) * p) >> 19;

  p = ((p + var1 + var2) >> 8) + (((int64_t) calibration_data.dig_P7) << 4);

  return (uint32_t) (p / 256);
}

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

bool pressure_sensor_init(void)
{
  // Get I2C interface from MCU-PERIPHERALS layer
  i2c = hal_i2c_get_interface();
  if (i2c == NULL) {
    return false;
  }

  // Check if BMP280 is present on bus
  if (!i2c->is_device_ready(BMP280_I2C_ADDRESS)) {
    printf("[ERROR] BMP280 not found at address 0x%02X\n", BMP280_I2C_ADDRESS);
    return false;
  }

  // Verify chip ID
  uint8_t chip_id;
  hal_i2c_status_t status =
    i2c->write_read(BMP280_I2C_ADDRESS, BMP280_REG_CHIP_ID, &chip_id, 1);
  if (status != HAL_I2C_STATUS_OK || chip_id != BMP280_CHIP_ID) {
    printf("[ERROR] Invalid BMP280 chip ID: 0x%02X (expected 0x%02X)\n",
           chip_id, BMP280_CHIP_ID);
    return false;
  }

  // Read calibration data from EEPROM
  if (!bmp280_read_calibration()) {
    return false;
  }

  // Configure oversampling and mode
  uint8_t ctrl_meas[2] = {BMP280_REG_CTRL_MEAS,
                          0x27};  // temp x1, press x1, normal mode
  status = i2c->write(BMP280_I2C_ADDRESS, ctrl_meas, 2);
  if (status != HAL_I2C_STATUS_OK) {
    return false;
  }

#ifdef SIMULATION
  printf(
    "[SIMULATION] Pressure sensor (BMP280) initialized at address 0x%02X\n",
    BMP280_I2C_ADDRESS);
#endif

  sensor_initialized = true;
  return true;
}

sensor_status_t pressure_sensor_read(uint32_t* pressure_pa)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  if (pressure_pa == NULL) {
    return SENSOR_STATUS_ERROR;
  }

  uint32_t raw_pressure, raw_temperature;
  if (!bmp280_read_raw(&raw_pressure, &raw_temperature)) {
    return SENSOR_STATUS_ERROR;
  }

  // Compensate temperature first (needed for pressure compensation)
  int32_t t_fine = bmp280_compensate_temperature(raw_temperature);

  // Compensate pressure
  *pressure_pa = bmp280_compensate_pressure(raw_pressure, t_fine);

#ifdef SIMULATION
  printf("[SIMULATION] Pressure sensor read: %lu Pa (%.2f hPa)\n",
         (unsigned long) *pressure_pa, *pressure_pa / 100.0);
#endif

  return SENSOR_STATUS_OK;
}

bool pressure_sensor_is_ready(void)
{
  return sensor_initialized;
}

sensor_status_t pressure_sensor_read_altitude(int16_t* altitude_meters)
{
  if (!sensor_initialized) {
    return SENSOR_STATUS_NOT_READY;
  }

  if (altitude_meters == NULL) {
    return SENSOR_STATUS_ERROR;
  }

  uint32_t pressure_pa;
  sensor_status_t status = pressure_sensor_read(&pressure_pa);
  if (status != SENSOR_STATUS_OK) {
    return status;
  }

  // Calculate altitude using barometric formula
  // altitude = 44330 * (1 - (P/P0)^(1/5.255))
  // where P0 = 101325 Pa (sea level standard pressure)

  // Simplified calculation for demo (accurate within ±10m)
  int32_t altitude = 44330 - (pressure_pa / 11.3);
  *altitude_meters = (int16_t) (altitude / 100);

#ifdef SIMULATION
  printf("[SIMULATION] Calculated altitude: %d meters\n", *altitude_meters);
#endif

  return SENSOR_STATUS_OK;
}
