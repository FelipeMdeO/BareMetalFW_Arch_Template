/******************************************************************************
 * @file  hal_i2c.c
 * @brief   I2C HAL implementation with interface pattern
 * @layer   MCU-PERIPHERALS
 *
 * @note  In real project, you would import vendor HAL libraries:
 *      - Silicon Labs: #include "em_i2c.h"
 *      - STM32:    #include "stm32f4xx_hal_i2c.h"
 *      - NXP:      #include "fsl_i2c.h"
 *      - Microchip:  #include "plib_i2c.h"
 *      - Texas Instr.: #include "driverlib/i2c.h"
 *****************************************************************************/

#include "../inc/mcu_hal.h"
#include <stdio.h>
#include <string.h>

/******************************************************************************
 * I2C PIN CONFIGURATION
 * Pins are defined in MCU-PERIPHERALS layer (hardware-specific)
 *****************************************************************************/

#define I2C_SCL_PORT HAL_GPIO_PORT_B
#define I2C_SCL_PIN HAL_GPIO_PIN_2
#define I2C_SDA_PORT HAL_GPIO_PORT_B
#define I2C_SDA_PIN HAL_GPIO_PIN_3

/******************************************************************************
 * PRIVATE VARIABLES
 *****************************************************************************/

static bool i2c_initialized = false;
static hal_i2c_speed_t current_speed = HAL_I2C_SPEED_STANDARD;

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static void i2c_start(void);
static void i2c_stop(void);

/******************************************************************************
 * PRIVATE FUNCTIONS - Low-level I2C operations
 *****************************************************************************/

/**
 * @brief Generate I2C START condition
 */
__attribute__((unused)) static void i2c_start(void)
{
#ifdef SIMULATION
  // In real hardware: set SDA low while SCL is high
#else
  // Real hardware (Silicon Labs):
  // I2C_Transfer(I2C0, &i2c_transfer);

  // Real hardware (STM32):
  // HAL_I2C_Master_Transmit(&hi2c1, ...);
#endif
}

/**
 * @brief Generate I2C STOP condition
 */
__attribute__((unused)) static void i2c_stop(void)
{
#ifdef SIMULATION
  // In real hardware: set SDA high while SCL is high
#else
  // Real hardware (Silicon Labs):
  // (handled automatically by I2C_Transfer)

  // Real hardware (STM32):
  // (handled automatically by HAL_I2C functions)
#endif
}

/**
 * @brief Wait for I2C ACK/NACK
 */
__attribute__((unused)) static bool i2c_wait_ack(void)
{
#ifdef SIMULATION
  // Simulation: always ACK
  return true;
#else
  // Real hardware (Silicon Labs):
  // return (i2c_transfer.status == i2cTransferDone);

  // Real hardware (STM32):
  // return (HAL_I2C_GetState(&hi2c1) == HAL_I2C_STATE_READY);
#endif
}

/******************************************************************************
 * I2C INTERFACE IMPLEMENTATION
 *****************************************************************************/

/**
 * @brief Write data to I2C device
 */
static hal_i2c_status_t hal_i2c_write_impl(uint8_t device_address,
                                           const uint8_t* data, uint16_t size)
{
  if (!i2c_initialized || data == NULL || size == 0) {
    return HAL_I2C_STATUS_ERROR;
  }

#ifdef SIMULATION
  printf("[SIMULATION] I2C write to 0x%02X: ", device_address);
  for (uint16_t i = 0; i < size; i++) {
    printf("0x%02X ", data[i]);
  }
  printf("(%u bytes)\n", size);
  return HAL_I2C_STATUS_OK;
#else
  // Real hardware (Silicon Labs):
  // I2C_TransferSeq_TypeDef seq;
  // seq.addr = device_address << 1;
  // seq.flags = I2C_FLAG_WRITE;
  // seq.buf[0].data = (uint8_t *)data;
  // seq.buf[0].len = size;
  // I2C_TransferReturn_TypeDef ret = I2C_TransferInit(I2C0, &seq);
  // while (ret == i2cTransferInProgress) {
  //   ret = I2C_Transfer(I2C0);
  // }
  // return (ret == i2cTransferDone) ? HAL_I2C_STATUS_OK : HAL_I2C_STATUS_ERROR;

  // Real hardware (STM32):
  // HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1, device_address
  // << 1,
  //                            (uint8_t*)data, size, HAL_MAX_DELAY);
  // return (status == HAL_OK) ? HAL_I2C_STATUS_OK : HAL_I2C_STATUS_ERROR;
#endif
}

/**
 * @brief Read data from I2C device
 */
static hal_i2c_status_t hal_i2c_read_impl(uint8_t device_address, uint8_t* data,
                                          uint16_t size)
{
  if (!i2c_initialized || data == NULL || size == 0) {
    return HAL_I2C_STATUS_ERROR;
  }

#ifdef SIMULATION
  // Simulate read with dummy data
  for (uint16_t i = 0; i < size; i++) {
    data[i] = 0xAA + i;  // Dummy pattern
  }
  printf("[SIMULATION] I2C read from 0x%02X: ", device_address);
  for (uint16_t i = 0; i < size; i++) {
    printf("0x%02X ", data[i]);
  }
  printf("(%u bytes)\n", size);
  return HAL_I2C_STATUS_OK;
#else
  // Real hardware sequence:
  // 1. Send START condition
  i2c_start();

  // 2. Send device address + READ bit
  // hal_i2c_send_byte((device_address << 1) | 0x01);
  if (!i2c_wait_ack()) {
    i2c_stop();
    return HAL_I2C_STATUS_NACK;
  }

  // 3. Read data bytes
  for (uint16_t i = 0; i < size; i++) {
    // data[i] = hal_i2c_receive_byte();
    // if (i < size - 1) {
    //   hal_i2c_send_ack();
    // } else {
    //   hal_i2c_send_nack();  // NACK on last byte
    // }
  }

  // 4. Send STOP condition
  i2c_stop();

  return HAL_I2C_STATUS_OK;
#endif
}

/**
 * @brief Write register address and read data (combined transaction)
 */
static hal_i2c_status_t hal_i2c_write_read_impl(uint8_t device_address,
                                                uint8_t reg_address,
                                                uint8_t* data, uint16_t size)
{
  if (!i2c_initialized || data == NULL || size == 0) {
    return HAL_I2C_STATUS_ERROR;
  }

#ifdef SIMULATION
  printf("[SIMULATION] I2C write-read from 0x%02X, reg 0x%02X: ",
         device_address, reg_address);
  // Simulate read with dummy data
  for (uint16_t i = 0; i < size; i++) {
    data[i] = reg_address + i;  // Dummy pattern based on register
  }
  for (uint16_t i = 0; i < size; i++) {
    printf("0x%02X ", data[i]);
  }
  printf("(%u bytes)\n", size);
  return HAL_I2C_STATUS_OK;
#else
  // Real hardware (Silicon Labs):
  // I2C_TransferSeq_TypeDef seq;
  // seq.addr = device_address << 1;
  // seq.flags = I2C_FLAG_WRITE_READ;
  // seq.buf[0].data = &reg_address;
  // seq.buf[0].len = 1;
  // seq.buf[1].data = data;
  // seq.buf[1].len = size;
  // I2C_TransferReturn_TypeDef ret = I2C_TransferInit(I2C0, &seq);
  // while (ret == i2cTransferInProgress) {
  //   ret = I2C_Transfer(I2C0);
  // }
  // return (ret == i2cTransferDone) ? HAL_I2C_STATUS_OK : HAL_I2C_STATUS_ERROR;

  // Real hardware (STM32):
  // HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, device_address << 1,
  // reg_address,
  //                        I2C_MEMADD_SIZE_8BIT, data, size, HAL_MAX_DELAY);
  // return (status == HAL_OK) ? HAL_I2C_STATUS_OK : HAL_I2C_STATUS_ERROR;
#endif
}

/**
 * @brief Configure I2C speed
 */
static hal_i2c_status_t hal_i2c_config_impl(hal_i2c_speed_t speed)
{
  if (!i2c_initialized) {
    return HAL_I2C_STATUS_ERROR;
  }

#ifdef SIMULATION
  const char* speed_str = (speed == HAL_I2C_SPEED_STANDARD)
                            ? "STANDARD (100kHz)"
                          : (speed == HAL_I2C_SPEED_FAST) ? "FAST (400kHz)"
                                                          : "FAST_PLUS (1MHz)";
  printf("[SIMULATION] I2C speed configured: %s\n", speed_str);
  current_speed = speed;
  return HAL_I2C_STATUS_OK;
#else
  // Real hardware (Silicon Labs):
  // I2C_Init_TypeDef init = I2C_INIT_DEFAULT;
  // switch (speed) {
  //   case HAL_I2C_SPEED_STANDARD:
  //     init.freq = I2C_FREQ_STANDARD_MAX;  // 100 kHz
  //     break;
  //   case HAL_I2C_SPEED_FAST:
  //     init.freq = I2C_FREQ_FAST_MAX;    // 400 kHz
  //     break;
  //   case HAL_I2C_SPEED_FAST_PLUS:
  //     init.freq = I2C_FREQ_FASTPLUS_MAX;  // 1 MHz
  //     break;
  // }
  // I2C_Init(I2C0, &init);

  // Real hardware (STM32):
  // hi2c1.Init.ClockSpeed = (speed == HAL_I2C_SPEED_STANDARD) ? 100000 :
  // 400000; HAL_I2C_Init(&hi2c1);

  current_speed = speed;
  return HAL_I2C_STATUS_OK;
#endif
}

/**
 * @brief Check if I2C device is ready (responds to address)
 */
static bool hal_i2c_is_device_ready_impl(uint8_t device_address)
{
  if (!i2c_initialized) {
    return false;
  }

#ifdef SIMULATION
  // Simulate: common I2C addresses are always ready
  bool ready = (device_address == 0x44 || device_address == 0x48 ||
                device_address == 0x76 || device_address == 0x77);
  printf("[SIMULATION] I2C device 0x%02X is %s\n", device_address,
         ready ? "ready" : "not ready");
  return ready;
#else
  // Real hardware (Silicon Labs):
  // I2C_TransferSeq_TypeDef seq;
  // seq.addr = device_address << 1;
  // seq.flags = I2C_FLAG_WRITE;
  // seq.buf[0].data = NULL;
  // seq.buf[0].len = 0;
  // I2C_TransferReturn_TypeDef ret = I2C_TransferInit(I2C0, &seq);
  // return (ret == i2cTransferDone);

  // Real hardware (STM32):
  // HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(&hi2c1, device_address <<
  // 1, 3, 100); return (status == HAL_OK);
#endif
}

/******************************************************************************
 * I2C INTERFACE INSTANCE (Singleton)
 *****************************************************************************/

static const i2c_interface_t i2c_interface = {
  .write = hal_i2c_write_impl,
  .read = hal_i2c_read_impl,
  .write_read = hal_i2c_write_read_impl,
  .config = hal_i2c_config_impl,
  .is_device_ready = hal_i2c_is_device_ready_impl};

/******************************************************************************
 * PUBLIC FUNCTIONS
 *****************************************************************************/

/**
 * @brief Initialize I2C peripheral
 *
 * Pins are configured here in MCU-PERIPHERALS layer:
 * - SCL: Port B, Pin 2
 * - SDA: Port B, Pin 3
 */
bool hal_i2c_init(void)
{
  if (i2c_initialized) {
    return true;  // Already initialized
  }

#ifdef SIMULATION
  printf(
    "[SIMULATION] I2C initialized (SCL: PORT_B PIN_2, SDA: PORT_B PIN_3)\n");
  i2c_initialized = true;
  current_speed = HAL_I2C_SPEED_STANDARD;
  return true;
#else
  // Real hardware initialization:

  // 1. Enable I2C clock (Silicon Labs)
  // CMU_ClockEnable(cmuClock_I2C0, true);

  // 1. Enable I2C clock (STM32)
  // __HAL_RCC_I2C1_CLK_ENABLE();

  // 2. Configure GPIO pins for I2C alternate function
  // Silicon Labs:
  // GPIO_PinModeSet(gpioPortB, 2, gpioModeWiredAnd, 1);  // SCL
  // GPIO_PinModeSet(gpioPortB, 3, gpioModeWiredAnd, 1);  // SDA

  // STM32:
  // GPIO_InitTypeDef GPIO_InitStruct = {0};
  // GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;  // PB6=SCL, PB7=SDA
  // GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  // GPIO_InitStruct.Pull = GPIO_PULLUP;
  // GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  // GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  // HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  // 3. Initialize I2C peripheral (Silicon Labs)
  // I2C_Init_TypeDef init = I2C_INIT_DEFAULT;
  // init.freq = I2C_FREQ_STANDARD_MAX;  // 100 kHz
  // I2C_Init(I2C0, &init);

  // 3. Initialize I2C peripheral (STM32)
  // hi2c1.Instance = I2C1;
  // hi2c1.Init.ClockSpeed = 100000;  // 100 kHz
  // hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  // hi2c1.Init.OwnAddress1 = 0;
  // hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  // hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  // HAL_I2C_Init(&hi2c1);

  i2c_initialized = true;
  current_speed = HAL_I2C_SPEED_STANDARD;
  return true;
#endif
}

/**
 * @brief Get I2C interface (singleton pattern)
 *
 * Upper layers (DRIVER) use this to access I2C:
 * const i2c_interface_t *i2c = hal_i2c_get_interface();
 * i2c->write(0x48, data, size);
 */
const i2c_interface_t* hal_i2c_get_interface(void)
{
  return &i2c_interface;
}
