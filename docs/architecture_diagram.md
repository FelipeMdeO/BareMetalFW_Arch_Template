# Detailed Architecture Diagram

## Layer Overview

```
╔═══════════════════════════════════════════════════════════════════╗
║                         APP LAYER                                 ║
║                                                                   ║
║  ┌──────────────┐      ┌─────────────────┐                        ║
║  │   main.c     │──────│ app_manager.c   │                        ║
║  │              │      │                 │                        ║
║  │ - Initialize │      │ - Main loop     │                        ║
║  │ - Setup      │      │ - Coordination  │                        ║
║  └──────────────┘      └─────────────────┘                        ║
║         │                      │                                  ║
╚═════════│══════════════════════│══════════════════════════════════╝
          │                      │
          │ allowed calls        │
          ↓                      ↓
╔═══════════════════════════════════════════════════════════════════╗
║                       CONTROL LAYER                               ║
║                                                                   ║
║  ┌─────────────────────┐      ┌──────────────────┐                ║
║  │temperature_control.c│      │ alarm_control.c  │                ║
║  │                     │      │                  │                ║
║  │ - PID algorithm     │      │ - Fault detect   │                ║
║  │ - Setpoint          │      │ - Limits         │                ║
║  │ - Calculate action  │      │ - Notifications  │                ║
║  └─────────────────────┘      └──────────────────┘                ║
║         │                             │                           ║
╚═════════│═════════════════════════════│═══════════════════════════╝
          │                             │
          │ allowed calls               │
          ↓                             ↓
╔═══════════════════════════════════════════════════════════════════╗
║                       DRIVER LAYER                                ║
║                                                                   ║
║  ┌────────────────┐  ┌──────────────┐  ┌─────────────────┐        ║
║  │ sensor_driver.c│  │ uart_driver.c│  │  gpio_driver.c  │        ║
║  │                │  │              │  │                 │        ║
║  │ - Read ADC     │  │ - TX/RX      │  │ - Set/Clear     │        ║
║  │ - Calibration  │  │ - Buffer     │  │ - Toggle        │        ║
║  │ - Filtering    │  │ - Baudrate   │  │ - Read state    │        ║
║  └────────────────┘  └──────────────┘  └─────────────────┘        ║
║         │                   │                    │                ║
╚═════════│═══════════════════│════════════════════│════════════════╝
          │                   │                    │
          ↓                   ↓                    ↓
    ┌─────────┐         ┌─────────┐         ┌──────────┐
    │ Hardware│         │ Hardware│         │ Hardware │
    │ Sensor  │         │  UART   │         │   GPIO   │
    └─────────┘         └─────────┘         └──────────┘
```

## Data Flow - Practical Example

### Scenario: Temperature Reading and Fan Control

```
1. APP requests check
   main.c: app_manager_run()
     │
     ↓
2. CONTROL processes request
   app_manager.c: temperature_control_update()
     │
     ↓
3. CONTROL reads sensor
   temperature_control.c: sensor_driver_read_temperature()
     │
     ↓
4. DRIVER accesses hardware
   sensor_driver.c: ADC_Read() → returns raw value
     │
     ↓ (return)
5. CONTROL receives data and processes
   temperature_control.c: calculates real temperature, applies algorithm
     │
     ↓
6. CONTROL decides action
   temperature_control.c: returns command (on/off)
     │
     ↓ (return)
7. APP receives decision
   app_manager.c: gpio_driver_set_fan()
     │
     ↓
8. DRIVER executes command
   gpio_driver.c: Set_GPIO_Pin() → turns fan on
```

## Module Dependencies

```
main.c
  └── depends on: app_manager.h
  
app_manager.c
  ├── depends on: temperature_control.h
  ├── depends on: alarm_control.h
  └── depends on: gpio_driver.h (optional, for direct actions)
  
temperature_control.c
  └── depends on: sensor_driver.h
  
alarm_control.c
  └── depends on: uart_driver.h
  
sensor_driver.c
  └── depends on: no internal modules (only HAL/registers)
  
uart_driver.c
  └── depends on: no internal modules (only HAL/registers)
  
gpio_driver.c
  └── depends on: no internal modules (only HAL/registers)
```

## Header Inclusion Rules

### ❌ NEVER DO:
```c
// In sensor_driver.c
#include "temperature_control.h"  // WRONG! Driver cannot include Control

// In temperature_control.c
#include "app_manager.h"          // WRONG! Control cannot include App
```

### ✅ CORRECT:
```c
// In app_manager.c
#include "temperature_control.h"  // OK! App can include Control
#include "gpio_driver.h"          // OK! App can include Driver

// In temperature_control.c
#include "sensor_driver.h"        // OK! Control can include Driver

// In sensor_driver.c
#include "hardware_registers.h"   // OK! Driver includes only HAL/hardware
```

## Communication Interface (Callbacks)

When lower layers need to notify upper layers, we use **callbacks**:

```
┌──────────┐
│   APP    │ registers callback
│          │────────────────────────┐
└──────────┘                        │
                                    ↓
┌──────────┐               ┌──────────────┐
│ CONTROL  │               │    DRIVER    │
│          │               │              │
│          │←──────────────│ calls callback when event occurs
└──────────┘               └──────────────┘
```

Example:
```c
// Driver registers function pointer
void uart_driver_register_rx_callback(void (*callback)(uint8_t data));

// App/Control registers its function
uart_driver_register_rx_callback(&my_receive_handler);

// Driver calls when data is received
if (rx_callback != NULL) {
    rx_callback(received_byte);
}
```
