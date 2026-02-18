# Actuator Driver API Reference

## Overview

The **Actuator Driver** provides a hardware abstraction layer for logical actuators (LEDs, Fan, Heater, Alarm) in the DRIVER layer. It uses an interface pattern for better testability and consistency with other drivers.

## Quick Start

### Include Header
```c
#include "driver.h"  // Public DRIVER layer interface
```

### Get Interface (Recommended)
```c
const actuator_interface_t *actuator = actuator_driver_get_interface();
```

### Initialize and Use
```c
// Initialize LED
actuator->init(ACTUATOR_LED_STATUS, ACTUATOR_MODE_OUTPUT);

// Turn LED on
actuator->set(ACTUATOR_LED_STATUS, true);

// Toggle LED
actuator->toggle(ACTUATOR_LED_STATUS);

// Read state
bool is_on = actuator->get(ACTUATOR_LED_STATUS);

// Check if initialized
if (actuator->is_initialized(ACTUATOR_FAN)) {
    actuator->set(ACTUATOR_FAN, true);
}
```

## Actuator IDs

| Enum Value | Description | Hardware Mapping |
|------------|-------------|------------------|
| `ACTUATOR_LED_STATUS` | Status indicator LED | PORT_A, PIN_0 |
| `ACTUATOR_LED_ERROR` | Error indicator LED | PORT_A, PIN_1 |
| `ACTUATOR_FAN` | Cooling fan | PORT_B, PIN_0 |
| `ACTUATOR_HEATER` | Heating element | PORT_B, PIN_1 |
| `ACTUATOR_ALARM` | Audible/visual alarm | PORT_C, PIN_0 |

## Actuator Modes

| Enum Value | Description |
|------------|-------------|
| `ACTUATOR_MODE_OUTPUT` | Configure as output (for controlling devices) |
| `ACTUATOR_MODE_INPUT` | Configure as input (for reading signals) |
| `ACTUATOR_MODE_INPUT_PULLUP` | Configure as input with pull-up resistor |

## Interface Functions

### `init()`
```c
bool (*init)(actuator_id_t actuator, actuator_mode_t mode);
```
Initializes the specified actuator.

**Parameters:**
- `actuator`: Actuator ID (e.g., `ACTUATOR_LED_STATUS`)
- `mode`: Operating mode (e.g., `ACTUATOR_MODE_OUTPUT`)

**Returns:** `true` if successful, `false` otherwise

**Example:**
```c
if (actuator->init(ACTUATOR_FAN, ACTUATOR_MODE_OUTPUT)) {
    // Fan initialized successfully
}
```

### `set()`
```c
void (*set)(actuator_id_t actuator, bool state);
```
Sets the actuator to a specific state.

**Parameters:**
- `actuator`: Actuator ID
- `state`: `true` = ON/HIGH, `false` = OFF/LOW

**Example:**
```c
actuator->set(ACTUATOR_LED_STATUS, true);   // Turn on status LED
actuator->set(ACTUATOR_FAN, false);         // Turn off fan
```

### `get()`
```c
bool (*get)(actuator_id_t actuator);
```
Reads the current state of the actuator.

**Parameters:**
- `actuator`: Actuator ID

**Returns:** Current state (`true` = ON/HIGH, `false` = OFF/LOW)

**Example:**
```c
if (actuator->get(ACTUATOR_LED_ERROR)) {
    // Error LED is currently on
}
```

### `toggle()`
```c
void (*toggle)(actuator_id_t actuator);
```
Toggles the actuator state (ON→OFF or OFF→ON).

**Parameters:**
- `actuator`: Actuator ID

**Example:**
```c
// Blink LED
actuator->toggle(ACTUATOR_LED_STATUS);
```

### `is_initialized()`
```c
bool (*is_initialized)(actuator_id_t actuator);
```
Checks if the actuator has been initialized.

**Parameters:**
- `actuator`: Actuator ID

**Returns:** `true` if initialized, `false` otherwise

**Example:**
```c
if (!actuator->is_initialized(ACTUATOR_HEATER)) {
    actuator->init(ACTUATOR_HEATER, ACTUATOR_MODE_OUTPUT);
}
```

## Usage Examples

### Example 1: Status LED Control
```c
const actuator_interface_t *actuator = actuator_driver_get_interface();

// Initialize
actuator->init(ACTUATOR_LED_STATUS, ACTUATOR_MODE_OUTPUT);

// Turn on during system operation
actuator->set(ACTUATOR_LED_STATUS, true);

// Blink to indicate activity
for (int i = 0; i < 3; i++) {
    actuator->toggle(ACTUATOR_LED_STATUS);
    delay_ms(200);
}
```

### Example 2: Temperature Control with Fan
```c
const actuator_interface_t *actuator = actuator_driver_get_interface();

// Initialize fan
actuator->init(ACTUATOR_FAN, ACTUATOR_MODE_OUTPUT);

// Control based on temperature
if (temperature > THRESHOLD_HIGH) {
    actuator->set(ACTUATOR_FAN, true);  // Turn on cooling
} else if (temperature < THRESHOLD_LOW) {
    actuator->set(ACTUATOR_FAN, false); // Turn off cooling
}

// Check current fan state
bool fan_running = actuator->get(ACTUATOR_FAN);
```

### Example 3: Alarm System
```c
const actuator_interface_t *actuator = actuator_driver_get_interface();

// Initialize alarm
actuator->init(ACTUATOR_ALARM, ACTUATOR_MODE_OUTPUT);

// Trigger alarm on error
if (error_detected) {
    actuator->set(ACTUATOR_ALARM, true);
    
    // Flash error LED
    actuator->set(ACTUATOR_LED_ERROR, true);
    delay_ms(100);
    actuator->set(ACTUATOR_LED_ERROR, false);
}
```

### Example 4: Initialization Check Pattern
```c
const actuator_interface_t *actuator = actuator_driver_get_interface();

// Safe initialization pattern
actuator_id_t required_actuators[] = {
    ACTUATOR_LED_STATUS,
    ACTUATOR_LED_ERROR,
    ACTUATOR_FAN,
    ACTUATOR_HEATER,
    ACTUATOR_ALARM
};

bool all_initialized = true;

for (int i = 0; i < 5; i++) {
    if (!actuator->is_initialized(required_actuators[i])) {
        actuator->init(required_actuators[i], ACTUATOR_MODE_OUTPUT);
        
        if (!actuator->is_initialized(required_actuators[i])) {
            all_initialized = false;
            // Handle initialization failure
        }
    }
}

if (all_initialized) {
    // System ready - indicate with status LED
    actuator->set(ACTUATOR_LED_STATUS, true);
}
```

## See Also

- [actuator_driver_usage.md](actuator_driver_usage.md) - Usage guide and examples
- [actuator_driver_rationale.md](actuator_driver_rationale.md) - Complete architectural rationale
- [src/driver/inc/driver.h](../src/driver/inc/driver.h) - Complete interface definition
- [src/driver/src/actuator_driver.c](../src/driver/src/actuator_driver.c) - Implementation
