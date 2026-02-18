# Layered Architecture Rules

## 📋 Executive Summary

This document defines clear communication rules between the 3 system layers.

## 🎯 Fundamental Principles

### 1. Unidirectional Dependencies
Dependencies ALWAYS flow from top to bottom:
```
APP ──────────> CONTROL ──────────> DRIVER
        │                    │
        │                    │
        └────────────────────┴──────> DRIVER
```

### 2. Clear Hierarchy
- **Upper Layer** can call **Lower Layer**
- **Lower Layer** NEVER calls **Upper Layer**

## ✅ Permission Matrix

| Who calls → | APP | CONTROL | DRIVER |
|-------------|-----|---------|--------|
| **APP**     | ✅  | ✅      | ✅     |
| **CONTROL** | ❌  | ✅      | ✅     |
| **DRIVER**  | ❌  | ❌      | ✅     |

### Legend:
- ✅ = Allowed
- ❌ = Forbidden

## 📝 Detailed Rules

### APP LAYER (Application)

**CAN:**
- ✅ Call any CONTROL function
- ✅ Call any DRIVER function
- ✅ Include CONTROL and DRIVER headers
- ✅ Coordinate flow between CONTROL and DRIVER

**CANNOT:**
- ❌ Be called by CONTROL or DRIVER
- ❌ Have its headers included by CONTROL or DRIVER

**Correct code example:**
```c
// In app_manager.c
#include "temperature_control.h"  // OK
#include "gpio_driver.h"          // OK

void app_manager_run(void) {
    temperature_control_update();  // OK
    gpio_driver_set(PIN_LED, true); // OK
}
```

### CONTROL LAYER (Control)

**CAN:**
- ✅ Call any DRIVER function
- ✅ Include DRIVER headers
- ✅ Implement business logic
- ✅ Process data from DRIVERS

**CANNOT:**
- ❌ Call APP functions
- ❌ Include APP headers
- ❌ Be called directly by DRIVER

**Correct code example:**
```c
// In temperature_control.c
#include "sensor_driver.h"  // OK - Control can include Driver

// ❌ WRONG - never do this:
// #include "app_manager.h"  // FORBIDDEN!

void temperature_control_update(void) {
    int16_t temp;
    sensor_driver_read_temperature(&temp);  // OK
}
```

### DRIVER LAYER (Hardware)

**CAN:**
- ✅ Access hardware registers
- ✅ Implement communication protocols
- ✅ Call other DRIVER modules

**CANNOT:**
- ❌ Call CONTROL functions
- ❌ Call APP functions
- ❌ Include CONTROL or APP headers
- ❌ Contain business logic

**Correct code example:**
```c
// In sensor_driver.c
// No includes from CONTROL or APP

// ❌ WRONG - never do this:
// #include "temperature_control.h"  // FORBIDDEN!
// #include "app_manager.h"          // FORBIDDEN!

sensor_status_t sensor_driver_read(uint16_t *value) {
    *value = ADC->DATA;  // OK - direct hardware access
    return SENSOR_STATUS_OK;
}
```

## 🔄 How to Communicate Bottom-Up?

Since DRIVER cannot call CONTROL, we use **callbacks**:

### Callback Pattern

```c
// In DRIVER (sensor_driver.h)
typedef void (*sensor_callback_t)(uint16_t value);
void sensor_driver_register_callback(sensor_callback_t callback);

// In CONTROL (temperature_control.c)
static void my_sensor_handler(uint16_t value) {
    // Process data
}

void temperature_control_init(void) {
    // Register callback in driver
    sensor_driver_register_callback(&my_sensor_handler);
}

// In DRIVER (sensor_driver.c) - in ISR or internal function
void sensor_driver_internal_function(void) {
    uint16_t value = read_hardware();
    
    if (callback != NULL) {
        callback(value);  // Calls registered function from CONTROL
    }
}
```

## 🚫 Violation Examples

### ❌ Violation 1: DRIVER calling CONTROL
```c
// In sensor_driver.c
#include "temperature_control.h"  // ❌ WRONG!

void sensor_driver_read(void) {
    uint16_t value = ADC->DATA;
    temperature_control_process(value);  // ❌ FORBIDDEN!
}
```

**Fix:** Use callback
```c
// sensor_driver.c
static sensor_callback_t callback = NULL;

void sensor_driver_register_callback(sensor_callback_t cb) {
    callback = cb;
}

void sensor_driver_read(void) {
    uint16_t value = ADC->DATA;
    if (callback != NULL) {
        callback(value);  // ✅ OK
    }
}
```

### ❌ Violation 2: CONTROL calling APP
```c
// In temperature_control.c
#include "app_manager.h"  // ❌ WRONG!

void temperature_control_update(void) {
    if (temp > limit) {
        app_manager_shutdown();  // ❌ FORBIDDEN!
    }
}
```

**Fix:** Return status for APP to decide
```c
// temperature_control.c
bool temperature_control_update(void) {
    if (temp > limit) {
        return false;  // ✅ Indicates problem
    }
    return true;
}

// app_manager.c
void app_manager_run(void) {
    if (!temperature_control_update()) {
        // APP decides what to do
        shutdown_system();  // ✅ OK
    }
}
```

## 📊 Compliance Verification

### Code Review Checklist

When reviewing code, check:

**For files in APP:**
- [ ] Not included by CONTROL or DRIVER?
- [ ] Includes only CONTROL and DRIVER headers?

**For files in CONTROL:**
- [ ] Not included by DRIVER?
- [ ] Does not include APP headers?
- [ ] Includes only DRIVER headers?

**For files in DRIVER:**
- [ ] Does not include APP or CONTROL headers?
- [ ] Contains only hardware access code?
- [ ] Uses callbacks to notify upper layers?

## 🔧 Validation Tools

### Automatic Verification with Grep

```bash
# Check if DRIVER includes CONTROL or APP (should return empty)
grep -r "#include.*control\|#include.*app" src/driver/

# Check if CONTROL includes APP (should return empty)
grep -r "#include.*app" src/control/
```

### Validation Script

```bash
#!/bin/bash
# validate_architecture.sh

ERRORS=0

# Check violations in DRIVER
if grep -r "#include.*control\|#include.*app" src/driver/; then
    echo "ERROR: Driver cannot include Control or App"
    ERRORS=$((ERRORS+1))
fi

# Check violations in CONTROL
if grep -r "#include.*app" src/control/; then
    echo "ERROR: Control cannot include App"
    ERRORS=$((ERRORS+1))
fi

if [ $ERRORS -eq 0 ]; then
    echo "✅ Valid architecture!"
else
    echo "❌ Found $ERRORS violations"
    exit 1
fi
```

## 📚 References

- Clean Architecture (Robert C. Martin)
- Layered Architecture Pattern
