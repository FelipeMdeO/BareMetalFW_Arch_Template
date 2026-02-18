/******************************************************************************
 * @file  hal_gpio.c
 * @brief   GPIO HAL implementation with ID mapping
 * @layer   MCU-PERIPHERALS
 *
 * @note  In real project, you would import vendor HAL libraries:
 *      - Silicon Labs: #include "em_gpio.h"
 *      - STM32:    #include "stm32f4xx_hal_gpio.h"
 *      - NXP:      #include "fsl_gpio.h"
 *      - Microchip:  #include "plib_gpio.h"
 *      - Texas Instr.: #include "driverlib/gpio.h"
 *****************************************************************************/

#include "../inc/mcu_hal.h"
#include <stdio.h>  // For simulation printf

/******************************************************************************
 * HARDWARE REGISTER SIMULATION
 * In real project: these would be pointers to physical registers
 * Example: #define GPIOA ((GPIO_TypeDef *) GPIOA_BASE)
 *****************************************************************************/

static struct
{
  uint32_t mode_reg;
  uint32_t data_out;
  uint32_t data_in;
} gpio_ports[3] = {0};

/******************************************************************************
 * GPIO ID MAPPING
 * Maps logical GPIO IDs to physical PORT/PIN/MODE
 *****************************************************************************/

static gpio_config_t gpio_map[GPIO_ID_COUNT];
static bool gpio_mapping_initialized = false;

/******************************************************************************
 * GPIO INTERRUPT SUPPORT
 *****************************************************************************/

// Interrupt configuration for each GPIO
typedef struct
{
  bool enabled;
  hal_gpio_irq_edge_t edge;
  hal_gpio_irq_callback_t callback;
  bool last_state;
} gpio_irq_config_t;

static gpio_irq_config_t gpio_irq_configs[GPIO_ID_COUNT] = {0};
static uint32_t system_time_ms = 0;  // Simulated system time

/******************************************************************************
 * PRIVATE FUNCTIONS - Direct hardware access (internal only)
 *****************************************************************************/

void hal_gpio_clock_enable(hal_gpio_port_t port)
{
#ifdef SIMULATION
  printf("[SIMULATION] GPIO clock enabled for PORT_%c\n", 'A' + port);
  (void) port;
#else
  // Real hardware (Silicon Labs):
  // CMU_ClockEnable(cmuClock_GPIO, true);

  // Real hardware (STM32):
  // __HAL_RCC_GPIOA_CLK_ENABLE();
#endif
}

void hal_gpio_init_pin(hal_gpio_port_t port, hal_gpio_pin_t pin,
                       hal_gpio_mode_t mode)
{
#ifdef SIMULATION
  if (port < 3) {
    uint32_t mode_bits = (uint32_t) mode << (pin * 4);
    gpio_ports[port].mode_reg |= mode_bits;

    const char* mode_str = (mode == HAL_GPIO_MODE_OUTPUT_PUSHPULL) ? "OUTPUT"
                           : (mode == HAL_GPIO_MODE_INPUT_PULLUP)
                             ? "INPUT_PULLUP"
                             : "INPUT";
    printf("[SIMULATION] GPIO init: PORT_%c PIN_%d as %s\n", 'A' + port, pin,
           mode_str);
  }
#else
  // Real hardware (Silicon Labs):
  // GPIO_PinModeSet(gpioPortA, pin, gpioModePushPull, 0);

  // Real hardware (STM32):
  // GPIO_InitTypeDef GPIO_InitStruct = {0};
  // GPIO_InitStruct.Pin = GPIO_PIN_0;
  // GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  // HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#endif
}

void hal_gpio_set_pin(hal_gpio_port_t port, hal_gpio_pin_t pin)
{
#ifdef SIMULATION
  if (port < 3) {
    gpio_ports[port].data_out |= (1U << pin);
    printf("[SIMULATION] GPIO set: PORT_%c PIN_%d = HIGH\n", 'A' + port, pin);
  }
#else
  // Real hardware (Silicon Labs):
  // GPIO_PinOutSet(gpioPortA, pin);

  // Real hardware (STM32):
  // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
#endif
}

void hal_gpio_clear_pin(hal_gpio_port_t port, hal_gpio_pin_t pin)
{
#ifdef SIMULATION
  if (port < 3) {
    gpio_ports[port].data_out &= ~(1U << pin);
    printf("[SIMULATION] GPIO clear: PORT_%c PIN_%d = LOW\n", 'A' + port, pin);
  }
#else
  // Real hardware (Silicon Labs):
  // GPIO_PinOutClear(gpioPortA, pin);

  // Real hardware (STM32):
  // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
#endif
}

bool hal_gpio_read_pin(hal_gpio_port_t port, hal_gpio_pin_t pin)
{
#ifdef SIMULATION
  if (port < 3) {
    bool state = (gpio_ports[port].data_out & (1U << pin)) != 0;
    printf("[SIMULATION] GPIO read: PORT_%c PIN_%d = %s\n", 'A' + port, pin,
           state ? "HIGH" : "LOW");
    return state;
  }
  return false;
#else
  // Real hardware (Silicon Labs):
  // return GPIO_PinInGet(gpioPortA, pin);

  // Real hardware (STM32):
  // return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
#endif
}

void hal_gpio_toggle_pin(hal_gpio_port_t port, hal_gpio_pin_t pin)
{
#ifdef SIMULATION
  if (port < 3) {
    gpio_ports[port].data_out ^= (1U << pin);
    bool state = (gpio_ports[port].data_out & (1U << pin)) != 0;
    printf("[SIMULATION] GPIO toggle: PORT_%c PIN_%d = %s\n", 'A' + port, pin,
           state ? "HIGH" : "LOW");
  }
#else
  // Real hardware (Silicon Labs):
  // GPIO_PinOutToggle(gpioPortA, pin);

  // Real hardware (STM32):
  // HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0);
#endif
}

/******************************************************************************
 * GPIO ID-BASED FUNCTIONS (internal only)
 * Upper layers (CONTROL) use GPIO IDs, this layer handles physical mapping
 *****************************************************************************/

/**
 * @brief Initialize GPIO mapping from configuration
 *
 * Upper layers (CONTROL) provide the configuration, this layer stores the
 * mapping.
 *
 * @param config Array of GPIO configurations
 * @param count Number of configurations
 * @return true if successful
 */
bool hal_gpio_init_from_config(const gpio_config_t* config, uint8_t count)
{
  if (config == NULL || count > GPIO_ID_COUNT) {
    return false;
  }

  // Store the mapping
  for (uint8_t i = 0; i < count; i++) {
    if (config[i].id >= GPIO_ID_COUNT) {
      return false;  // Invalid ID
    }

    gpio_map[config[i].id] = config[i];

    // Initialize the physical pin
    hal_gpio_init_pin(config[i].port, config[i].pin, config[i].mode);

    // If output, set initial state to OFF
    if (config[i].mode == HAL_GPIO_MODE_OUTPUT_PUSHPULL) {
      hal_gpio_clear_pin(config[i].port, config[i].pin);
    }
  }

  gpio_mapping_initialized = true;
  return true;
}

/******************************************************************************
 * PUBLIC FUNCTIONS - Exported to upper layers
 *****************************************************************************/

/**
 * @brief Set GPIO by ID
 */
void hal_gpio_set_by_id(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return;
  }

  hal_gpio_set_pin(gpio_map[id].port, gpio_map[id].pin);
}

/**
 * @brief Clear GPIO by ID
 */
void hal_gpio_clear_by_id(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return;
  }

  hal_gpio_clear_pin(gpio_map[id].port, gpio_map[id].pin);
}

/**
 * @brief Read GPIO by ID
 */
bool hal_gpio_read_by_id(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return false;
  }

  return hal_gpio_read_pin(gpio_map[id].port, gpio_map[id].pin);
}

/**
 * @brief Toggle GPIO by ID
 */
void hal_gpio_toggle_by_id(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return;
  }

  hal_gpio_toggle_pin(gpio_map[id].port, gpio_map[id].pin);
}

/******************************************************************************
 * GPIO INTERRUPT FUNCTIONS
 *****************************************************************************/

/**
 * @brief Enable GPIO interrupt
 *
 * @param id       GPIO ID
 * @param edge     Interrupt trigger edge
 * @param callback Callback function to call on interrupt
 * @return true if success, false otherwise
 */
bool hal_gpio_enable_interrupt(gpio_id_t id, hal_gpio_irq_edge_t edge,
                               hal_gpio_irq_callback_t callback)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT || callback == NULL) {
    return false;
  }

  gpio_irq_configs[id].enabled = true;
  gpio_irq_configs[id].edge = edge;
  gpio_irq_configs[id].callback = callback;
  gpio_irq_configs[id].last_state = hal_gpio_read_by_id(id);

#ifdef SIMULATION
  printf("[SIMULATION] GPIO IRQ enabled for %s (edge=%d)\n",
         gpio_map[id].description, edge);
#else
  // Real hardware (Silicon Labs):
  // GPIO_IntConfig(port, pin, rising, falling, true);

  // Real hardware (STM32):
  // HAL_NVIC_SetPriority(EXTIx_IRQn, priority, 0);
  // HAL_NVIC_EnableIRQ(EXTIx_IRQn);
#endif

  return true;
}

/**
 * @brief Disable GPIO interrupt
 *
 * @param id GPIO ID
 */
void hal_gpio_disable_interrupt(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return;
  }

  gpio_irq_configs[id].enabled = false;

#ifdef SIMULATION
  printf("[SIMULATION] GPIO IRQ disabled for %s\n", gpio_map[id].description);
#else
  // Real hardware: disable interrupt
#endif
}

/**
 * @brief Get system time in milliseconds
 *
 * @return Current system time in ms
 */
uint32_t hal_get_system_time_ms(void)
{
#ifdef SIMULATION
  // Simulate incrementing time
  system_time_ms++;
  return system_time_ms;
#else
  // Real hardware: use SysTick or timer
  // return HAL_GetTick(); // STM32
  // return xTaskGetTickCount() * portTICK_PERIOD_MS; // FreeRTOS
  return 0;
#endif
}

/**
 * @brief GPIO interrupt handler (called by ISR)
 *
 * This simulates what would happen in a real interrupt.
 * In real hardware, this would be called by EXTIx_IRQHandler.
 *
 * @param id GPIO ID that triggered interrupt
 */
void hal_gpio_irq_handler(gpio_id_t id)
{
  if (!gpio_mapping_initialized || id >= GPIO_ID_COUNT) {
    return;
  }

  if (!gpio_irq_configs[id].enabled) {
    return;
  }

  // Read current pin state
  bool current_state = hal_gpio_read_by_id(id);
  bool last_state = gpio_irq_configs[id].last_state;

  // Check if this edge should trigger
  bool trigger = false;
  switch (gpio_irq_configs[id].edge) {
  case HAL_GPIO_IRQ_RISING:
    trigger = (!last_state && current_state);
    break;
  case HAL_GPIO_IRQ_FALLING:
    trigger = (last_state && !current_state);
    break;
  case HAL_GPIO_IRQ_BOTH:
    trigger = (last_state != current_state);
    break;
  }

  if (trigger && gpio_irq_configs[id].callback != NULL) {
    // Call registered callback
    gpio_irq_configs[id].callback(id, current_state);
  }

  // Update last state
  gpio_irq_configs[id].last_state = current_state;
}
