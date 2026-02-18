/******************************************************************************
 * @file  main.c
 * @brief   Application entry point
 * @layer   APP (Application Layer)
 *
 * @description
 *   This is the embedded system entry point.
 *   Demonstrates how APP layer coordinates the entire system.
 *
 *****************************************************************************/

#include "../../control/inc/control.h"  // APP can include CONTROL
#include "../inc/app.h"
#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * MAIN FUNCTION
 *****************************************************************************/

/**
 * @brief Program entry point
 * @return Does not return (infinite loop)
 */
int main(void)
{
  // ========================================================================
  // PHASE 0: BOARD INITIALIZATION
  // ========================================================================
  // Initialize board hardware through CONTROL layer
  // APP → board_init() [CONTROL] → mcu_peripheral_init() [MCU-PERIPHERALS]
  // This follows the architecture rules: APP does not directly call
  // MCU-PERIPHERALS
  // ========================================================================

  if (!board_init()) {
    // Critical error: Board initialization failed
    while (1)
      ;  // Hang - system cannot function
  }

  // ========================================================================
  // PHASE 1: APPLICATION INITIALIZATION
  // ========================================================================
  // APP Manager initializes all APP modules:
  // - app_cooling (temperature & PWM)
  // - app_hmi (buttons & LEDs)
  // - app_msg (USB communication)
  // Each module calls CONTROL layer, which uses already-initialized
  // peripherals
  // ========================================================================

  bool init_success = app_manager_init();

  if (!init_success) {
    // Initialization failed: stuck here
    while (1) {
      // In real system: could try reset or enter safe mode
    }
  }

  // ========================================================================
  // PHASE 2: MAIN LOOP
  // ========================================================================
  // Continuous system execution - runs all APP modules
  // ========================================================================

  while (1) {
    // APP Manager coordinates all APP modules:
    // 1. app_msg_run() - Process USB messages
    // 2. app_hmi_run() - Read buttons, update LEDs
    // 3. app_cooling_run() - Update temperature control & PWM
    //
    // Each module calls CONTROL layer (never DRIVER directly)
    app_manager_run();

    // Small delay (in real system, could be sleep mode)
    // In real project: delay_ms(100); or WFI (Wait For Interrupt)
    for (volatile uint32_t i = 0; i < 100000; i++) {
      // Simple delay
    }
  }

  // Never reaches here
  return 0;
}

/******************************************************************************
 * CALL FLOW DEMONSTRATION
 *****************************************************************************/

/*
 * EXECUTION FLOW EXAMPLE:
 *
 * main()
 *   │
 *   ├─> app_manager_init()
 *   │   │
 *   │   ├─> app_cooling_init()      [APP MODULE]
 *   │   │   └─> temperature_control_init()  [APP → CONTROL]
 *   │   │       └─> temperature_sensor_init()  [CONTROL → DRIVER]
 *   │   │         └─> hal_adc_init()  [DRIVER → MCU-PERIPHERALS]
 *   │   │
 *   │   ├─> app_hmi_init()        [APP MODULE]
 *   │   │   └─> hmi_control_init()      [APP → CONTROL]
 *   │   │       └─> (uses MCU-PERIPHERALS) [CONTROL → MCU-PERIPHERALS]
 *   │   │
 *   │   └─> app_msg_init()        [APP MODULE]
 *   │       └─> alarm_control_init()    [APP → CONTROL]
 *   │         └─> uart_driver_init()  [CONTROL → DRIVER]
 *   │             └─> hal_uart_init() [DRIVER → MCU-PERIPHERALS]
 *   │
 *   └─> Infinite loop:
 *     │
 *     └─> app_manager_run()
 *         │
 *         ├─> app_msg_run()            [APP MODULE]
 *         │   └─> (processes USB messages)
 *         │       └─> temperature_control_set_setpoint()  [APP → CONTROL]
 *         │
 *         ├─> app_hmi_run()            [APP MODULE]
 *         │   └─> (reads buttons, updates LEDs)
 *         │       └─> actuator_control_set_led_status()  [APP -> CONTROL]
 *         │
 *         └─> app_cooling_run()          [APP MODULE]
 *           └─> temperature_control_get_status()  [APP -> CONTROL]
 *               └─> temperature_sensor_read()  [CONTROL -> DRIVER]
 *                 └─> hal_adc_read()  [DRIVER -> MCU-PERIPHERALS]
 */
/*
 * Call Chain Example:
 *         alarm_control_check()       [APP -> CONTROL]
 *
 *         alarm_control_trigger()     [APP -> CONTROL]
 *           └─> uart_driver_send()    [CONTROL -> DRIVER]
 *               └─> hal_uart_transmit() [DRIVER -> MCU-PERIPHERALS]
 *
 *         temperature_control_apply_outputs() [APP -> CONTROL]
 *           └─> actuator_control_set_fan()  [CONTROL -> CONTROL]
         └─> actuator_driver_set()     [CONTROL -> DRIVER]
       └─> hal_gpio_set_pin() [DRIVER -> MCU-PERIPHERALS]

     actuator_control_toggle_led()   [APP -> CONTROL]
     └─> actuator_driver_toggle()    [CONTROL -> DRIVER]
 *               └─> hal_gpio_toggle()   [DRIVER -> MCU-PERIPHERALS]
 */

/******************************************************************************
 * ARCHITECTURE RULES DEMONSTRATED
 *****************************************************************************/

/*
 * ALLOWED (examples in this code):
 *
 * 1. APP calls CONTROL:
 *  - app_manager.c → temperature_control_init()
 *  - app_manager.c → alarm_control_check()
 *  - app_manager.c → actuator_control_set_fan()
 *
 * 2. CONTROL calls DRIVER:
 *  - temperature_control.c → temperature_sensor_read()
 *  - alarm_control.c → uart_driver_send()
 *
 * 3. CONTROL calls MCU-PERIPHERALS:
 *  - temperature_control.c can include hal_adc.h (if needed)
 *
 * 4. DRIVER calls MCU-PERIPHERALS:
 *  - temperature_sensor_driver.c → hal_adc_read()
 *  - actuator_driver.c → hal_gpio_set_pin()
 *  - uart_driver.c → hal_uart_transmit_byte()
 *
 * FORBIDDEN (does not exist in this code):
 *
 * 1. APP calls DRIVER directly:
 *  - app_manager.c does NOT include actuator_driver.h
 *  - app_manager.c does NOT include driver.h
 *
 * 2. APP calls MCU-PERIPHERALS:
 *  - app_manager.c does NOT include hal_*.h
 *
 * 3. DRIVER calls CONTROL:
 *  - temperature_sensor_driver.c does NOT include control.h
 *
 * 4. DRIVER calls APP:
 *  - uart_driver.c does NOT include app_manager.h
 *
 * 5. CONTROL calls APP:
 *  - temperature_control.c does NOT include app_manager.h
 *
 * 6. MCU-PERIPHERALS calls anything:
 *  - hal_gpio.c does NOT include any other layer
 */
