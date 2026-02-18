/******************************************************************************
 * @file  mcu_peripheral_init.c
 * @brief   MCU-PERIPHERALS Layer - Peripheral Initialization Module
 *
 * @layer   MCU-PERIPHERALS (Hardware Abstraction Layer)
 *
 * @description
 *   Centralized initialization of all MCU peripherals.
 *   Similar to driver_init in reference project.
 *   This is the lowest layer - initializes hardware before any other layer.
 *
 *****************************************************************************/

#include "../inc/mcu_hal.h"
#include "mcu_peripheral_internal.h"  // Internal functions for MCU-PERIPHERALS layer
#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * Private Data
 *****************************************************************************/

static bool peripherals_initialized = false;
static bool gpio_initialized = false;

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static void clock_system_init(void);
static bool gpio_peripheral_init(const gpio_config_t* gpio_config,
                                 uint8_t count);
static bool adc_peripheral_init(void);
static bool uart_peripheral_init(void);
static bool i2c_peripheral_init(void);
static bool timer_peripheral_init(void);
static void interrupt_controller_init(void);
static void watchdog_init(void);
static bool mcu_config_gpios(const gpio_config_t* gpio_config, uint8_t count);

/******************************************************************************
 * Private Functions
 *****************************************************************************/

/**
 * @brief Initialize clock system
 *
 * In real project (Silicon Labs):
 *   CMU_ClockEnable(cmuClock_GPIO, true);
 *   CMU_ClockEnable(cmuClock_ADC0, true);
 *   CMU_ClockEnable(cmuClock_USART0, true);
 *
 * In real project (STM32):
 *   __HAL_RCC_GPIOA_CLK_ENABLE();
 *   __HAL_RCC_ADC1_CLK_ENABLE();
 *   __HAL_RCC_USART1_CLK_ENABLE();
 */
static void clock_system_init(void)
{
  // Mock: Enable clocks for all peripherals
  // In real hardware, this would configure PLL, oscillators, etc.

  // Enable GPIO clocks
  hal_gpio_clock_enable(HAL_GPIO_PORT_A);
  hal_gpio_clock_enable(HAL_GPIO_PORT_B);
  hal_gpio_clock_enable(HAL_GPIO_PORT_C);
}

/**
 * @brief Initialize GPIO peripherals
 *
 * Enables clocks and configures GPIO from provided configuration.
 * Configuration is provided by upper layers (CONTROL).
 */
static bool gpio_peripheral_init(const gpio_config_t* gpio_config,
                                 uint8_t gpio_count)
{
  // Enable GPIO clocks
  hal_gpio_clock_enable(HAL_GPIO_PORT_A);
  hal_gpio_clock_enable(HAL_GPIO_PORT_B);
  hal_gpio_clock_enable(HAL_GPIO_PORT_C);

  // Initialize GPIOs from configuration provided by upper layer
  // Configuration maps GPIO_ID → (PORT, PIN, MODE)
  if (!hal_gpio_init_from_config(gpio_config, gpio_count)) {
    return false;
  }

  return true;
}

/**
 * @brief Initialize ADC peripheral
 *
 * In real project (Silicon Labs):
 *   ADC_Init_TypeDef init = ADC_INIT_DEFAULT;
 *   ADC_Init(ADC0, &init);
 *
 * In real project (STM32):
 *   ADC_HandleTypeDef hadc1;
 *   HAL_ADC_Init(&hadc1);
 */
static bool adc_peripheral_init(void)
{
  if (!hal_adc_init()) {
    return false;
  }

  // In real system: Configure ADC channels, sampling time, resolution, etc.
  return true;
}

/**
 * @brief Initialize UART peripheral
 *
 * In real project (Silicon Labs):
 *   USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;
 *   USART_InitAsync(USART0, &init);
 *
 * In real project (STM32):
 *   UART_HandleTypeDef huart1;
 *   HAL_UART_Init(&huart1);
 */
static bool uart_peripheral_init(void)
{
  // Initialize UART with default baudrate
  if (!hal_uart_init(HAL_UART_BAUDRATE_115200)) {
    return false;
  }

  // In real system: Configure TX/RX pins, DMA, interrupts, etc.
  return true;
}

/**
 * @brief Initialize I2C peripheral
 *
 * In real project (Silicon Labs):
 *   I2C_Init_TypeDef init = I2C_INIT_DEFAULT;
 *   I2C_Init(I2C0, &init);
 *
 * In real project (STM32):
 *   I2C_HandleTypeDef hi2c1;
 *   HAL_I2C_Init(&hi2c1);
 */
static bool i2c_peripheral_init(void)
{
  // Initialize I2C with default speed (100 kHz standard mode)
  // Pins are configured inside hal_i2c_init() (SCL: PB2, SDA: PB3)
  if (!hal_i2c_init()) {
    return false;
  }

  // In real system: Configure I2C pins, DMA, interrupts, slave mode, etc.
  return true;
}

/**
 * @brief Initialize system timers
 *
 * In real project:
 *   - System tick timer (SysTick)
 *   - Real-time clock (RTC/RTCC)
 *   - Watchdog timer
 *   - PWM timers for fan control
 */
static bool timer_peripheral_init(void)
{
  // Mock: Initialize timers
  // In real system:
  //   - SysTick for OS tick (if using RTOS)
  //   - RTC for timestamping
  //   - Watchdog for system monitoring
  //   - PWM timers for motor control

  return true;
}

/**
 * @brief Initialize interrupt controller
 *
 * Configure NVIC priorities and enable interrupts.
 */
static void interrupt_controller_init(void)
{
  // Mock: Configure interrupt priorities
  // In real system (Cortex-M):
  //   NVIC_SetPriority(USART0_RX_IRQn, 2);
  //   NVIC_EnableIRQ(USART0_RX_IRQn);
  //   NVIC_SetPriority(ADC0_IRQn, 3);
  //   NVIC_EnableIRQ(ADC0_IRQn);
}

/**
 * @brief Initialize watchdog (if not in debug mode)
 *
 * In real project:
 *   #ifndef DEBUG
 *   WDOG_Init_TypeDef init = WDOG_INIT_DEFAULT;
 *   WDOGn_Init(DEFAULT_WDOG, &init);
 *   #endif
 */
static void watchdog_init(void)
{
#ifndef DEBUG
  // Mock: Initialize watchdog
  // Timeout: 2 seconds
  // Must call watchdog_feed() periodically
#endif
}

/******************************************************************************
 * Public Functions
 *****************************************************************************/

/**
 * @brief Initialize all MCU peripherals
 *
 * This is the first function called during system initialization.
 * Similar to driver_init() in reference project.
 *
 * Initialization order:
 *   1. Chip initialization (errata fixes, FPU, etc)
 *   2. Clock system
 *   3. GPIO peripheral (clocks + pin configuration)
 *   4. ADC peripheral
 *   5. UART peripheral
 *   6. Timers
 *   7. Interrupt controller
 *   8. Watchdog (production only)
 *
 * Note: ALL GPIO pins are configured here.
 * Upper layers only USE the already-configured GPIOs.
 *
 * @return true if initialization successful
 */
/**
 * @brief Initialize GPIO peripherals with provided configuration
 *
 * This function focuses only on GPIO initialization.
 * Accepts GPIO configuration from upper layer (CONTROL).
 *
 * @param gpio_config Array of GPIO configurations (GPIO_ID → PORT/PIN mapping)
 * @param gpio_count Number of GPIO configurations in array
 *
 * @return true if initialization successful
 */
static bool mcu_config_gpios(const gpio_config_t* gpio_config,
                             uint8_t gpio_count)
{
  if (gpio_initialized) {
    return true;  // Already initialized
  }

  // Initialize GPIO peripheral with config from upper layer
  if (!gpio_peripheral_init(gpio_config, gpio_count)) {
    return false;
  }

  gpio_initialized = true;
  return true;
}

/**
 * @brief Initialize all MCU peripherals (uses default GPIO config)
 *
 * This is the first function called during system initialization.
 *
 * Initialization order:
 *   1. Chip initialization (errata fixes, FPU, etc)
 *   2. Clock system
 *   3. GPIO peripheral (using default configuration)
 *   4. ADC peripheral
 *   5. UART peripheral
 *   6. I2C peripheral
 *   7. Timers
 *   8. Interrupt controller
 *   9. Watchdog (production only)
 *
 * @return true if initialization successful
 */
bool mcu_peripheral_init(void)
{
  if (peripherals_initialized) {
    return true;  // Already initialized
  }

  // 1. Chip-level initialization
  // In real project (Silicon Labs): CHIP_Init();
  // In real project (STM32): HAL_Init();

  // 2. Initialize clock system
  clock_system_init();

  // 3. Initialize GPIO peripheral with default configuration
  static const gpio_config_t default_config[] = {
    {GPIO_ID_STATUS_LED, HAL_GPIO_PORT_A, HAL_GPIO_PIN_0,
     HAL_GPIO_MODE_OUTPUT_PUSHPULL, "Status LED"},
    {GPIO_ID_ERROR_LED, HAL_GPIO_PORT_A, HAL_GPIO_PIN_1,
     HAL_GPIO_MODE_OUTPUT_PUSHPULL, "Error LED"},
    {GPIO_ID_BUTTON_START, HAL_GPIO_PORT_C, HAL_GPIO_PIN_0,
     HAL_GPIO_MODE_INPUT_PULLUP, "Button START"},
    {GPIO_ID_BUTTON_STOP, HAL_GPIO_PORT_C, HAL_GPIO_PIN_1,
     HAL_GPIO_MODE_INPUT_PULLUP, "Button STOP"},
    {GPIO_ID_BUTTON_MODE, HAL_GPIO_PORT_C, HAL_GPIO_PIN_2,
     HAL_GPIO_MODE_INPUT_PULLUP, "Button MODE"},
    {GPIO_ID_FAN_CONTROL, HAL_GPIO_PORT_B, HAL_GPIO_PIN_0,
     HAL_GPIO_MODE_OUTPUT_PUSHPULL, "Fan Control"},
    {GPIO_ID_HEATER_CONTROL, HAL_GPIO_PORT_B, HAL_GPIO_PIN_1,
     HAL_GPIO_MODE_OUTPUT_PUSHPULL, "Heater Control"},
  };

  if (!mcu_config_gpios(default_config,
                        sizeof(default_config) / sizeof(default_config[0]))) {
    return false;
  }

  // 4. Initialize ADC peripheral
  if (!adc_peripheral_init()) {
    return false;
  }

  // 5. Initialize UART peripheral
  if (!uart_peripheral_init()) {
    return false;
  }

  // 6. Initialize I2C peripheral
  if (!i2c_peripheral_init()) {
    return false;
  }

  // 7. Initialize timers
  if (!timer_peripheral_init()) {
    return false;
  }

  // 8. Configure interrupt controller
  interrupt_controller_init();

  // 9. Initialize watchdog (production only)
#ifndef DEBUG
  watchdog_init();
#endif

  peripherals_initialized = true;
  return true;
}

/**
 * @brief Feed watchdog timer
 *
 * Must be called periodically in main loop.
 * In real project: WDOGn_Feed(DEFAULT_WDOG);
 */
void mcu_watchdog_feed(void)
{
#ifndef DEBUG
  // Mock: Reset watchdog counter
#endif
}

/**
 * @brief Software reset
 *
 * Trigger system reset via software.
 * In real project: SCB->AIRCR = 0x05FA0004UL;
 */
void mcu_system_reset(void)
{
  // Mock: Software reset
  // In real system, this writes to AIRCR register to trigger reset

  // Cortex-M: SCB->AIRCR = (0x5FA << 16) | SCB_AIRCR_SYSRESETREQ_Msk;
  // This triggers a full system reset

  // For simulation: infinite loop (system will need hardware reset)
  while (1)
    ;
}

/**
 * @brief Get peripheral initialization status
 */
bool mcu_peripheral_is_initialized(void)
{
  return peripherals_initialized;
}

/**
 * @brief Get GPIO initialization status
 *
 * Upper layers (CONTROL) should check this before using GPIO functions.
 */
bool mcu_gpio_is_initialized(void)
{
  return gpio_initialized;
}
