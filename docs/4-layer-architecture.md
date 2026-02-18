# 4-Layer Architecture

## 📊 Complete Diagram

```
╔═══════════════════════════════════════════════════════════════════╗
║                        APP LAYER                                  ║
║                   (Application / Coordination)                    ║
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
          │  APP can call        │
          │  ONLY CONTROL        │
          ↓                      ↓
╔═══════════════════════════════════════════════════════════════════╗
║                      CONTROL LAYER                                ║
║                 (Business Logic / Algorithms)                     ║
║                                                                   ║
║  ┌──────────────────┐  ┌──────────────────┐  ┌────────────────┐   ║
║  │temperature_      │  │ alarm_control.c  │  │ actuator_      │   ║
║  │control.c         │  │                  │  │ control.c      │   ║
║  │                  │  │ - Detection      │  │                │   ║
║  │ - PID algorithm  │  │ - Notifications  │  │ - Actuators    │   ║
║  │ - Setpoint       │  │ - Limits         │  │ - LEDs         │   ║
║  └──────────────────┘  └──────────────────┘  └────────────────┘   ║
║         │                      │                     │            ║
╚═════════│══════════════════════│═════════════════════│════════════╝
          │                      │                     │
          │  CONTROL can call    │                     │
          │  DRIVER and MCU-PERIPH│                    │
          ↓                      ↓                     ↓
╔═══════════════════════════════════════════════════════════════════╗
║                       DRIVER LAYER                                ║
║              (Sensor and Actuator Drivers)                        ║
║                                                                   ║
║  ┌────────────────┐  ┌──────────────┐  ┌─────────────────┐        ║
║  │ sensor_driver │  │ gpio_driver  │  │  uart_driver    │         ║
║  │               │  │              │  │                 │         ║
║  │ - Temp sensor │  │ - LED        │  │ - Communication │         ║
║  │ - Calibration │  │ - Relay      │  │ - Protocol      │         ║
║  │ - Filtering   │  │ - Buzzer     │  │ - Buffer        │         ║
║  └────────────────┘  └──────────────┘  └─────────────────┘        ║
║         │                   │                    │                ║
╚═════════│═══════════════════│════════════════════│════════════════╝
          │                   │                    │
          │  DRIVER can call  │                    │
          │  ONLY MCU-PERIPH  │                    │
          ↓                   ↓                    ↓
╔═══════════════════════════════════════════════════════════════════╗
║                   MCU-PERIPHERALS LAYER                           ║
║           (Vendor HAL / MCU Registers)                            ║
║                                                                   ║
║  ┌────────────┐  ┌────────────┐  ┌────────────┐  ┌───────────┐    ║
║  │ hal_gpio.c │  │ hal_adc.c  │  │ hal_uart.c │  │ hal_spi.c │    ║
║  │            │  │            │  │            │  │           │    ║
║  │ - PinSet   │  │ - ADC_Read │  │ - TX/RX    │  │ - Transfer│    ║
║  │ - PinClear │  │ - Init     │  │ - Init     │  │ - Init    │    ║
║  └────────────┘  └────────────┘  └────────────┘  └───────────┘    ║
║         │              │               │               │          ║
╚═════════│══════════════│═══════════════│═══════════════│══════════╝
          │              │               │               │
          ↓              ↓               ↓               ↓
    ┌─────────────────────────────────────────────────────────┐
    │           MICROCONTROLLER HARDWARE                      │
    │  (Physical registers - GPIO, ADC, UART, SPI, etc)       │
    └─────────────────────────────────────────────────────────┘
```

## 🎯 Access Rules

### ✅ ALLOWED:

| Layer | Can call |
|-------|----------|
| **APP** | **CONTROL** only |
| **CONTROL** | **DRIVER** + **MCU-PERIPHERALS** |
| **DRIVER** | **MCU-PERIPHERALS** only |
| **MCU-PERIPHERALS** | Nothing (base layer) |

### ❌ FORBIDDEN:

- **APP** → ~~DRIVER~~ ❌
- **APP** → ~~MCU-PERIPHERALS~~ ❌
- **CONTROL** → ~~APP~~ ❌
- **DRIVER** → ~~CONTROL~~ ❌
- **DRIVER** → ~~APP~~ ❌
- **MCU-PERIPHERALS** → ~~Anything~~ ❌

## 📦 Detailed Responsibilities

### 1️⃣ APP (Application)
**What it does:**
- Coordinates general application flow
- Manages high-level states
- Calls CONTROL modules
- Main system loop

**What it does NOT do:**
- ❌ Does not access drivers directly
- ❌ Does not contain business logic
- ❌ Does not access hardware

**Code example:**
```c
// app_manager.c
#include "temperature_control.h"  // ✅ OK
#include "actuator_control.h"     // ✅ OK

void app_manager_run(void) {
    // Coordinates via CONTROL
    temperature_control_update();
    actuator_control_set_fan(true);
}
```

### 2️⃣ CONTROL (Control)
**What it does:**
- Implements algorithms (PID, FSM, etc)
- Processes sensor data
- Makes business decisions
- Triggers drivers as needed

**What it does NOT do:**
- ❌ Does not coordinate general flow (that's APP)
- ❌ Does not call APP

**Code example:**
```c
// temperature_control.c
#include "sensor_driver.h"       // ✅ OK - calls DRIVER
#include "../mcu-peripherals/hal_adc.h"  // ✅ OK - can call MCU-PERIPH

void temperature_control_update(void) {
    int16_t temp;
    sensor_driver_read_temperature(&temp);  // ✅ Calls DRIVER
    // ... control algorithm ...
}
```

### 3️⃣ DRIVER (Device Drivers)
**What it does:**
- Interface with **external sensors** (temperature, pressure, etc)
- Interface with **actuators** (motors, LEDs, relays)
- Interface with **external modules** (display, SD card, WiFi)
- Provides high-level API for devices

**What it does NOT do:**
- ❌ Does not contain business logic
- ❌ Does not call CONTROL or APP
- ❌ Does not access registers directly (uses MCU-PERIPHERALS)

**Code example:**
```c
// sensor_driver.c
#include "../mcu-peripherals/hal_adc.h"  // ✅ OK - uses MCU-PERIPH

sensor_status_t sensor_driver_read_temperature(int16_t *temp) {
    uint16_t raw = hal_adc_read(ADC_CHANNEL_0);  // ✅ Uses HAL
    *temp = convert_to_celsius(raw);
    return SENSOR_STATUS_OK;
}
```

### 4️⃣ MCU-PERIPHERALS (MCU HAL)
**What it does:**
- **Lowest layer** - direct hardware access
- Wraps vendor libraries
- GPIO, ADC, UART, SPI, I2C, PWM, Timers
- Register configuration

**What it does NOT do:**
- ❌ Does not call any other layer
- ❌ Does not contain external device logic

**Code example:**
```c
// hal_gpio.c
// NO includes from other layers!

void hal_gpio_set_pin(hal_gpio_port_t port, hal_gpio_pin_t pin) {
    // Real project with Silicon Labs:
    // GPIO_PinOutSet(gpioPortA, pin);
    
    // Real project with STM32:
    // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
}
```

## 🔄 Complete Data Flow

### Example: Temperature Reading and Control

```
1. main()
   └─> app_manager_run()                    [APP]
       │
       ↓
2. temperature_control_update()             [CONTROL]
   └─> sensor_driver_read_temperature()     [DRIVER]
       └─> hal_adc_read(channel)            [MCU-PERIPHERALS]
           └─> Access to ADC->DATA register [HARDWARE]
       
3. ← returns raw value                      [MCU-PERIPHERALS → DRIVER]
   
4. ← converts and returns temperature       [DRIVER → CONTROL]
   
5. Applies control algorithm                [CONTROL]
   Decision: turn on fan
   
6. actuator_control_set_fan(true)           [CONTROL]
   └─> gpio_driver_set(PIN_FAN, true)       [DRIVER]
       └─> hal_gpio_set_pin(port, pin)      [MCU-PERIPHERALS]
           └─> GPIO->DOUT |= (1 << pin)     [HARDWARE]

7. ← returns success                        [all levels]
```

## 💡 4-Layer Architecture Advantages

### ✨ Clear Separation of Responsibilities
- **APP**: "WHAT to do"
- **CONTROL**: "HOW to do it"
- **DRIVER**: "Interface with devices"
- **MCU-PERIPHERALS**: "Access to MCU hardware"

### 🔌 Maximum Portability
Changing MCU? **Only change MCU-PERIPHERALS!**
- STM32 → Silicon Labs: just rewrap hal_gpio, hal_adc, etc
- Drivers and Control remain the same

### 🧪 Testability
- **APP**: Mock CONTROL
- **CONTROL**: Mock DRIVER
- **DRIVER**: Mock MCU-PERIPHERALS
- **MCU-PERIPHERALS**: Can be tested separately

### 📝 Maintainability
- Sensor change? → only DRIVER
- Algorithm change? → only CONTROL
- General flow change? → only APP
- MCU change? → only MCU-PERIPHERALS

## 📋 Implementation Checklist

### To add a new sensor:
- [ ] Create driver in `driver/` (e.g., `humidity_sensor_driver.c`)
- [ ] Driver uses `mcu-peripherals/hal_*.h` to access hardware
- [ ] Create control module in `control/` (e.g., `humidity_control.c`)
- [ ] CONTROL calls the DRIVER
- [ ] APP calls only CONTROL

### To change microcontroller:
- [ ] Update `mcu-peripherals/hal_gpio.c` with new HAL
- [ ] Update `mcu-peripherals/hal_adc.c` with new HAL
- [ ] Update `mcu-peripherals/hal_uart.c` with new HAL
- [ ] **NOTHING ELSE NEEDS TO CHANGE!** ✅

## 🛡️ How to Maintain the Architecture

### During Code Review:
```bash
# Run the validator
make validate

# Should show:
# ✅ APP OK (only includes CONTROL)
# ✅ CONTROL OK (doesn't include APP)
# ✅ DRIVER OK (only includes MCU-PERIPHERALS)
# ✅ MCU-PERIPHERALS OK (base layer)
```

### Golden Rules:
1. **APP knows only CONTROL**
2. **CONTROL is the bridge between APP and hardware**
3. **DRIVER handles devices, not MCU peripherals**
4. **MCU-PERIPHERALS is isolated - NEVER imports other layers**

## 📚 Comparison with 3 Layers

| Aspect | 3 Layers | 4 Layers |
|--------|----------|----------|
| APP accesses Driver? | ✅ Yes | ❌ No |
| Portability | Medium | High |
| Concept separation | Good | Excellent |
| Change MCU | Touch Drivers | Touch only MCU-PERIPH |
| Complexity | Lower | Slightly higher |

**Conclusion**: 4 layers is better for projects that may change MCU or need maximum testability!

```
╔═══════════════════════════════════════════════════════════════════╗
║                        APP LAYER                                  ║
║                   (Application / Coordination)                    ║
║                                                                   ║
║  ┌──────────────┐      ┌─────────────────┐                      ║
║  │   main.c     │──────│ app_manager.c   │                      ║
║  │              │      │                 │                      ║
║  │ - Initialize │      │ - Main loop     │                      ║
║  │ - Setup      │      │ - Coordination  │                      ║
║  └──────────────┘      └─────────────────┘                      ║
║         │                      │                                 ║
╚═════════│══════════════════════│═════════════════════════════════╝
          │                      │
          │  APP can call        │
          │  ONLY CONTROL        │
          ↓                      ↓
╔═══════════════════════════════════════════════════════════════════╗
║                      CONTROL LAYER                                ║
║                 (Business Logic / Algorithms)                     ║
║                                                                   ║
║  ┌──────────────────┐  ┌──────────────────┐  ┌────────────────┐ ║
║  │temperature_      │  │ alarm_control.c  │  │ actuator_      │ ║
║  │control.c         │  │                  │  │ control.c      │ ║
║  │                  │  │ - Detection      │  │                │ ║
║  │ - PID algorithm  │  │ - Notifications  │  │ - Actuators    │ ║
║  │ - Setpoint       │  │ - Limits         │  │ - LEDs         │ ║
║  └──────────────────┘  └──────────────────┘  └────────────────┘ ║
║         │                      │                     │            ║
╚═════════│══════════════════════│═════════════════════│════════════╝
          │                      │                     │
          │  CONTROL can call    │                     │
          │  DRIVER & MCU-PERIPH │                     │
          ↓                      ↓                     ↓
╔═══════════════════════════════════════════════════════════════════╗
║                       DRIVER LAYER                                ║
║              (Sensor and Actuator Drivers)                        ║
║                                                                   ║
║  ┌────────────────┐  ┌──────────────┐  ┌─────────────────┐     ║
║  │ sensor_driver │  │ gpio_driver  │  │  uart_driver    │     ║
║  │               │  │              │  │                 │     ║
║  │ - Temp sensor │  │ - LED        │  │ - Communication │     ║
║  │ - Calibration │  │ - Relay      │  │ - Protocol      │     ║
║  │ - Filtering   │  │ - Buzzer     │  │ - Buffer        │     ║
║  └────────────────┘  └──────────────┘  └─────────────────┘     ║
║         │                   │                    │               ║
╚═════════│═══════════════════│════════════════════│═══════════════╝
          │                   │                    │
          │  DRIVER can call  │                    │
          │  ONLY MCU-PERIPH  │                    │
          ↓                   ↓                    ↓
╔═══════════════════════════════════════════════════════════════════╗
║                   MCU-PERIPHERALS LAYER                           ║
║           (Vendor HAL / MCU Registers)                            ║
║                                                                   ║
║  ┌────────────┐  ┌────────────┐  ┌────────────┐  ┌───────────┐ ║
║  │ hal_gpio.c │  │ hal_adc.c  │  │ hal_uart.c │  │ hal_spi.c │ ║
║  │            │  │            │  │            │  │           │ ║
║  │ - PinSet   │  │ - ADC_Read │  │ - TX/RX    │  │ - Transfer│ ║
║  │ - PinClear │  │ - Init     │  │ - Init     │  │ - Init    │ ║
║  └────────────┘  └────────────┘  └────────────┘  └───────────┘ ║
║         │              │               │               │         ║
╚═════════│══════════════│═══════════════│═══════════════│═════════╝
          │              │               │               │
          ↓              ↓               ↓               ↓
    ┌─────────────────────────────────────────────────────────┐
    │           MICROCONTROLLER HARDWARE                      │
    │  (Physical registers - GPIO, ADC, UART, SPI, etc)       │
    └─────────────────────────────────────────────────────────┘
```

## 🎯 Access Rules

### ✅ ALLOWED:

| Layer | Can call |
|-------|----------|
| **APP** | **CONTROL** only |
| **CONTROL** | **DRIVER** + **MCU-PERIPHERALS** |
| **DRIVER** | **MCU-PERIPHERALS** only |
| **MCU-PERIPHERALS** | Nothing (base layer) |

### ❌ FORBIDDEN:

- **APP** → ~~DRIVER~~ ❌
- **APP** → ~~MCU-PERIPHERALS~~ ❌
- **CONTROL** → ~~APP~~ ❌
- **DRIVER** → ~~CONTROL~~ ❌
- **DRIVER** → ~~APP~~ ❌
- **MCU-PERIPHERALS** → ~~Anything~~ ❌

## 📦 Detailed Responsibilities

### 1️⃣ APP (Application)
**What it does:**
- Coordinates general application flow
- Manages high-level states
- Calls CONTROL modules
- Main system loop

**What it does NOT do:**
- ❌ Does not access drivers directly
- ❌ Does not contain business logic
- ❌ Does not access hardware

**Code example:**
```c
// app_manager.c
#include "temperature_control.h"  // ✅ OK
#include "actuator_control.h"     // ✅ OK

void app_manager_run(void) {
    // Coordinates via CONTROL
    temperature_control_update();
    actuator_control_set_fan(true);
}
```

### 2️⃣ CONTROL (Control)
**What it does:**
- Implements algorithms (PID, FSM, etc)
- Processes sensor data
- Makes business decisions
- Triggers drivers as needed

**What it does NOT do:**
- ❌ Does not coordinate general flow (that's APP)
- ❌ Does not call APP

**Code example:**
```c
// temperature_control.c
#include "sensor_driver.h"       // ✅ OK - calls DRIVER
#include "../mcu-peripherals/hal_adc.h"  // ✅ OK - can call MCU-PERIPH

void temperature_control_update(void) {
    int16_t temp;
    sensor_driver_read_temperature(&temp);  // ✅ Calls DRIVER
    // ... control algorithm ...
}
```

### 3️⃣ DRIVER (Device Drivers)
**What it does:**
- Interface with **external sensors** (temperature, pressure, etc)
- Interface with **actuators** (motors, LEDs, relays)
- Interface with **external modules** (display, SD card, WiFi)
- Provides high-level API for devices

**What it does NOT do:**
- ❌ Does not contain business logic
- ❌ Does not call CONTROL or APP
- ❌ Does not access registers directly (uses MCU-PERIPHERALS)

**Code example:**
```c
// sensor_driver.c
#include "../mcu-peripherals/hal_adc.h"  // ✅ OK - uses MCU-PERIPH

sensor_status_t sensor_driver_read_temperature(int16_t *temp) {
    uint16_t raw = hal_adc_read(ADC_CHANNEL_0);  // ✅ Uses HAL
    *temp = convert_to_celsius(raw);
    return SENSOR_STATUS_OK;
}
```

### 4️⃣ MCU-PERIPHERALS (MCU HAL)
**What it does:**
- **Lowest layer** - direct hardware access
- Wraps vendor libraries
- GPIO, ADC, UART, SPI, I2C, PWM, Timers
- Register configuration

**What it does NOT do:**
- ❌ Does not call any other layer
- ❌ Does not contain external device logic

**Code example:**
```c
// hal_gpio.c
// NO includes from other layers!

void hal_gpio_set_pin(hal_gpio_port_t port, hal_gpio_pin_t pin) {
    // Real project with Silicon Labs:
    // GPIO_PinOutSet(gpioPortA, pin);
    
    // Real project with STM32:
    // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
}
```

## 🔄 Complete Data Flow

### Example: Temperature Reading and Control

```
1. main()
   └─> app_manager_run()                    [APP]
       │
       ↓
2. temperature_control_update()             [CONTROL]
   └─> sensor_driver_read_temperature()     [DRIVER]
       └─> hal_adc_read(channel)            [MCU-PERIPHERALS]
           └─> Access to ADC->DATA register [HARDWARE]
       
3. ← returns raw value                      [MCU-PERIPHERALS → DRIVER]
   
4. ← converts and returns temperature       [DRIVER → CONTROL]
   
5. Applies control algorithm                [CONTROL]
   Decision: turn on fan
   
6. actuator_control_set_fan(true)           [CONTROL]
   └─> gpio_driver_set(PIN_FAN, true)       [DRIVER]
       └─> hal_gpio_set_pin(port, pin)      [MCU-PERIPHERALS]
           └─> GPIO->DOUT |= (1 << pin)     [HARDWARE]

7. ← returns success                        [all levels]
```

## 💡 4-Layer Architecture Advantages

### ✨ Clear Separation of Responsibilities
- **APP**: "WHAT to do"
- **CONTROL**: "HOW to do it"
- **DRIVER**: "Interface with devices"
- **MCU-PERIPHERALS**: "Access to MCU hardware"

### 🔌 Maximum Portability
Changing MCU? **Only change MCU-PERIPHERALS!**
- STM32 → Silicon Labs: just rewrap hal_gpio, hal_adc, etc
- Drivers and Control remain the same

### 🧪 Testability
- **APP**: Mock CONTROL
- **CONTROL**: Mock DRIVER
- **DRIVER**: Mock MCU-PERIPHERALS
- **MCU-PERIPHERALS**: Can be tested separately

### 📝 Maintainability
- Sensor change? → only DRIVER
- Algorithm change? → only CONTROL
- General flow change? → only APP
- MCU change? → only MCU-PERIPHERALS

## 📋 Implementation Checklist

### To add a new sensor:
- [ ] Create driver in `driver/` (e.g., `humidity_sensor_driver.c`)
- [ ] Driver uses `mcu-peripherals/hal_*.h` to access hardware
- [ ] Create control module in `control/` (e.g., `humidity_control.c`)
- [ ] CONTROL calls the DRIVER
- [ ] APP calls only CONTROL

### To change microcontroller:
- [ ] Update `mcu-peripherals/hal_gpio.c` with new HAL
- [ ] Update `mcu-peripherals/hal_adc.c` with new HAL
- [ ] Update `mcu-peripherals/hal_uart.c` with new HAL
- [ ] **NOTHING ELSE NEEDS TO CHANGE!** ✅

## 🛡️ How to Maintain the Architecture

### During Code Review:
```bash
# Run the validator
make validate

# Should show:
# ✅ APP OK (only includes CONTROL)
# ✅ CONTROL OK (doesn't include APP)
# ✅ DRIVER OK (only includes MCU-PERIPHERALS)
# ✅ MCU-PERIPHERALS OK (base layer)
```

### Golden Rules:
1. **APP knows only CONTROL**
2. **CONTROL is the bridge between APP and hardware**
3. **DRIVER handles devices, not MCU peripherals**
4. **MCU-PERIPHERALS is isolated - NEVER imports other layers**

## 📚 Comparison with 3 Layers

| Aspect | 3 Layers | 4 Layers |
|--------|----------|----------|
| APP accesses Driver? | ✅ Yes | ❌ No |
| Portability | Medium | High |
| Concept separation | Good | Excellent |
| Change MCU | Touch Drivers | Touch only MCU-PERIPH |
| Complexity | Lower | Slightly higher |

**Conclusion**: 4 layers is better for projects that may change MCU or need maximum testability!
