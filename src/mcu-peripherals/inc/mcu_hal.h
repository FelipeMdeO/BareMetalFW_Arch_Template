/******************************************************************************
 * @file  mcu_hal.h
 * @brief   MCU-PERIPHERALS Layer - Public Interface
 *
 * @layer   MCU-PERIPHERALS (Hardware Abstraction Layer)
 *
 * @description
 *   This is the LOWEST layer - direct MCU hardware abstraction.
 *   Vendor libraries go here (e.g., STM32 HAL, Silicon Labs emlib).
 *   This header exports all HAL functions for upper layers.
 *
 *****************************************************************************/

#ifndef MCU_HAL_H
#define MCU_HAL_H

#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * GPIO HAL
 *****************************************************************************/

// GPIO IDs (logical abstraction - defined by upper layers)
typedef enum
{
  GPIO_ID_STATUS_LED = 0,
  GPIO_ID_ERROR_LED,
  GPIO_ID_BUTTON_START,
  GPIO_ID_BUTTON_STOP,
  GPIO_ID_BUTTON_MODE,
  GPIO_ID_FAN_CONTROL,
  GPIO_ID_HEATER_CONTROL,
  GPIO_ID_COUNT  // Total number of GPIOs
} gpio_id_t;

// GPIO ports (MCU register simulation)
typedef enum
{
  HAL_GPIO_PORT_A,
  HAL_GPIO_PORT_B,
  HAL_GPIO_PORT_C
} hal_gpio_port_t;

// Pins
typedef enum
{
  HAL_GPIO_PIN_0,
  HAL_GPIO_PIN_1,
  HAL_GPIO_PIN_2,
  HAL_GPIO_PIN_3,
  HAL_GPIO_PIN_4,
  HAL_GPIO_PIN_5
} hal_gpio_pin_t;

// Modes
typedef enum
{
  HAL_GPIO_MODE_INPUT,
  HAL_GPIO_MODE_OUTPUT_PUSHPULL,
  HAL_GPIO_MODE_INPUT_PULLUP
} hal_gpio_mode_t;

// GPIO configuration structure (passed from CONTROL to MCU-PERIPHERALS)
typedef struct
{
  gpio_id_t id;             // Logical GPIO ID
  hal_gpio_port_t port;     // Physical port
  hal_gpio_pin_t pin;       // Physical pin
  hal_gpio_mode_t mode;     // Pin mode
  const char* description;  // Description for debug
} gpio_config_t;

// GPIO Functions (logical ID access - used by CONTROL layer)
void hal_gpio_set_by_id(gpio_id_t id);
void hal_gpio_clear_by_id(gpio_id_t id);
bool hal_gpio_read_by_id(gpio_id_t id);
void hal_gpio_toggle_by_id(gpio_id_t id);

// GPIO Functions (direct pin access - used by DRIVER layer)
void hal_gpio_clock_enable(hal_gpio_port_t port);
void hal_gpio_init_pin(hal_gpio_port_t port, hal_gpio_pin_t pin,
                       hal_gpio_mode_t mode);
void hal_gpio_set_pin(hal_gpio_port_t port, hal_gpio_pin_t pin);
void hal_gpio_clear_pin(hal_gpio_port_t port, hal_gpio_pin_t pin);
bool hal_gpio_read_pin(hal_gpio_port_t port, hal_gpio_pin_t pin);
void hal_gpio_toggle_pin(hal_gpio_port_t port, hal_gpio_pin_t pin);

// GPIO Interrupt Functions
typedef enum
{
  HAL_GPIO_IRQ_RISING,   // Trigger on rising edge (0 -> 1)
  HAL_GPIO_IRQ_FALLING,  // Trigger on falling edge (1 -> 0)
  HAL_GPIO_IRQ_BOTH      // Trigger on both edges
} hal_gpio_irq_edge_t;

// Callback type for GPIO interrupts
typedef void (*hal_gpio_irq_callback_t)(gpio_id_t gpio_id, bool pin_state);

bool hal_gpio_enable_interrupt(gpio_id_t id, hal_gpio_irq_edge_t edge,
                               hal_gpio_irq_callback_t callback);
void hal_gpio_disable_interrupt(gpio_id_t id);
uint32_t hal_get_system_time_ms(void);  // Get system timestamp

/******************************************************************************
 * ADC HAL
 *****************************************************************************/

typedef enum
{
  HAL_ADC_CHANNEL_0,
  HAL_ADC_CHANNEL_1,
  HAL_ADC_CHANNEL_2,
  HAL_ADC_CHANNEL_3
} hal_adc_channel_t;

// ADC Functions
bool hal_adc_init(void);
uint16_t hal_adc_read(hal_adc_channel_t channel);
bool hal_adc_is_ready(void);

/******************************************************************************
 * UART HAL
 *****************************************************************************/

typedef enum
{
  HAL_UART_BAUDRATE_9600 = 9600,
  HAL_UART_BAUDRATE_115200 = 115200
} hal_uart_baudrate_t;

// UART Functions
bool hal_uart_init(hal_uart_baudrate_t baudrate);
void hal_uart_transmit_byte(uint8_t data);
bool hal_uart_data_available(void);
uint8_t hal_uart_receive_byte(void);

/******************************************************************************
 * I2C HAL
 *****************************************************************************/

typedef enum
{
  HAL_I2C_SPEED_STANDARD = 0,  // 100 kHz
  HAL_I2C_SPEED_FAST = 1,      // 400 kHz
  HAL_I2C_SPEED_FAST_PLUS = 2  // 1 MHz
} hal_i2c_speed_t;

typedef enum
{
  HAL_I2C_STATUS_OK = 0,
  HAL_I2C_STATUS_ERROR,
  HAL_I2C_STATUS_BUSY,
  HAL_I2C_STATUS_TIMEOUT,
  HAL_I2C_STATUS_NACK
} hal_i2c_status_t;

// I2C Interface structure (function pointers)
typedef struct
{
  /**
   * @brief Write data to I2C device
   * @param device_address 7-bit I2C device address
   * @param data Pointer to data buffer
   * @param size Number of bytes to write
   * @return Status of operation
   */
  hal_i2c_status_t (*write)(uint8_t device_address, const uint8_t* data,
                            uint16_t size);

  /**
   * @brief Read data from I2C device
   * @param device_address 7-bit I2C device address
   * @param data Pointer to receive buffer
   * @param size Number of bytes to read
   * @return Status of operation
   */
  hal_i2c_status_t (*read)(uint8_t device_address, uint8_t* data,
                           uint16_t size);

  /**
   * @brief Write register and read data (combined write-read transaction)
   * @param device_address 7-bit I2C device address
   * @param reg_address Register address to read from
   * @param data Pointer to receive buffer
   * @param size Number of bytes to read
   * @return Status of operation
   */
  hal_i2c_status_t (*write_read)(uint8_t device_address, uint8_t reg_address,
                                 uint8_t* data, uint16_t size);

  /**
   * @brief Configure I2C speed
   * @param speed I2C speed mode (STANDARD, FAST, FAST_PLUS)
   * @return Status of operation
   */
  hal_i2c_status_t (*config)(hal_i2c_speed_t speed);

  /**
   * @brief Check if I2C device is ready
   * @param device_address 7-bit I2C device address
   * @return true if device ACKs its address
   */
  bool (*is_device_ready)(uint8_t device_address);

} i2c_interface_t;

// Get I2C interface (singleton)
const i2c_interface_t* hal_i2c_get_interface(void);

// I2C initialization (called by mcu_peripheral_init)
bool hal_i2c_init(void);

/******************************************************************************
 * MCU PERIPHERAL INITIALIZATION
 *****************************************************************************/

// Peripheral Init Functions
bool mcu_peripheral_init(void);  // Uses default GPIO config
void mcu_watchdog_feed(void);
void mcu_system_reset(void);
bool mcu_peripheral_is_initialized(void);
bool mcu_gpio_is_initialized(void);

#endif /* MCU_HAL_H */
