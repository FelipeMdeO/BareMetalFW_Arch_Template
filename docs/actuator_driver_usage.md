# Actuator Driver - Clean Implementation

## Overview

The `actuator_driver.c` provides abstraction for logical actuators (LEDs, Fan, Heater, Alarm) in the DRIVER layer.

## Interface

### Available Types
```c
// Actuator IDs
typedef enum {
    ACTUATOR_LED_STATUS,   // Status indicator LED
    ACTUATOR_LED_ERROR,    // Error indicator LED
    ACTUATOR_FAN,          // Cooling fan
    ACTUATOR_HEATER,       // Heater
    ACTUATOR_ALARM         // Alarm
} actuator_id_t;

// Operation modes
typedef enum {
    ACTUATOR_MODE_OUTPUT,        // Output
    ACTUATOR_MODE_INPUT,         // Input
    ACTUATOR_MODE_INPUT_PULLUP   // Input with pull-up
} actuator_mode_t;
```

### Interface Structure
```c
typedef struct {
    bool (*init)(actuator_id_t actuator, actuator_mode_t mode);
    void (*set)(actuator_id_t actuator, bool state);
    bool (*get)(actuator_id_t actuator);
    void (*toggle)(actuator_id_t actuator);
    bool (*is_initialized)(actuator_id_t actuator);
} actuator_interface_t;
```

## Basic Usage

### Get Interface
```c
#include "driver.h"

// Get interface (singleton pattern)
const actuator_interface_t *actuator = actuator_driver_get_interface();
```

### Usage Examples
```c
// Initialize status LED
actuator->init(ACTUATOR_LED_STATUS, ACTUATOR_MODE_OUTPUT);

// Ligar LED
actuator->set(ACTUATOR_LED_STATUS, true);

// Toggle LED
actuator->toggle(ACTUATOR_LED_STATUS);

// Verificar estado
bool state = actuator->get(ACTUATOR_LED_STATUS);

// Verificar se está inicializado
if (actuator->is_initialized(ACTUATOR_FAN)) {
    actuator->set(ACTUATOR_FAN, true);
}
```

## Actuator Mapping

| Logical Actuator | Physical Hardware | Function |
|----------------|-----------------|--------|
| `ACTUATOR_LED_STATUS` | PORT_A, PIN_0 | Status indicator LED |
| `ACTUATOR_LED_ERROR` | PORT_A, PIN_1 | Error indicator LED |
| `ACTUATOR_FAN` | PORT_B, PIN_0 | Cooling fan |
| `ACTUATOR_HEATER` | PORT_B, PIN_1 | Heater |
| `ACTUATOR_ALARM` | PORT_C, PIN_0 | Audible/visual alarm |

## Documentation

- **[actuator_driver_rationale.md](actuator_driver_rationale.md)** - Complete architectural rationale
- **[actuator_driver_api.md](actuator_driver_api.md)** - Complete API reference with examples

## Conclusion

The `actuator_driver` provides a clean abstraction for logical actuators, maintaining proper separation between:
- **APP**: Business logic
- **CONTROL**: Control algorithms  
- **DRIVER**: Device abstraction (actuator_driver)
- **MCU-PERIPHERALS**: Microcontroller hardware (hal_gpio)
