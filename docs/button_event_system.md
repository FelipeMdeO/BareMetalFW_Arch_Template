# Button Event System - Interrupt-Based Architecture

## Overview

This document describes the interrupt-based button event system implemented in the 4-layer architecture. Instead of polling buttons periodically, the system captures button events via GPIO interrupts and stores them in a circular buffer for later processing.

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│ APP Layer                                                    │
│  └─ app_hmi.c: Processes button events from buffer          │
└──────────────────────────────┬──────────────────────────────┘
                               │ hmi_control_get_button_event()
┌──────────────────────────────▼──────────────────────────────┐
│ CONTROL Layer                                                │
│  └─ hmi_control.c: Provides event interface to APP          │
└──────────────────────────────┬──────────────────────────────┘
                               │ button_event_pop()
┌──────────────────────────────▼──────────────────────────────┐
│ DRIVER Layer                                                 │
│  ├─ button_event_driver.c: Circular buffer for events       │
│  └─ actuator_driver.c: ISR callback for button events       │
└──────────────────────────────┬──────────────────────────────┘
                               │ button_gpio_isr_callback()
┌──────────────────────────────▼──────────────────────────────┐
│ MCU-PERIPHERALS Layer                                        │
│  └─ gpio.c: GPIO interrupt handling and ISR                  │
└─────────────────────────────────────────────────────────────┘
```

## Components

### 1. Event Structure (DRIVER layer)

**File**: `src/driver/inc/driver.h`

```c
typedef enum
{
  BUTTON_EVENT_NONE,
  BUTTON_EVENT_PRESSED,   // Button pressed (0 -> 1)
  BUTTON_EVENT_RELEASED   // Button released (1 -> 0)
} button_event_type_t;

typedef struct
{
  uint8_t button_id;              // Which button (0, 1, 2, etc.)
  button_event_type_t event_type; // What happened
  uint8_t previous_state;         // Previous state (0 or 1)
  uint8_t current_state;          // Current state (0 or 1)
  uint32_t timestamp_ms;          // When event occurred
  bool pending;                   // Event is pending to be read
} button_event_t;
```

### 2. Circular Event Buffer (DRIVER layer)

**File**: `src/driver/src/button_event_driver.c`

A thread-safe circular buffer that stores button events:

- **Size**: 16 events (configurable)
- **ISR-safe**: Can be written from interrupt context
- **Overflow protection**: Drops events if buffer is full
- **API**:
  - `button_event_init()` - Initialize buffer
  - `button_event_push()` - Add event (called by ISR)
  - `button_event_pop()` - Get and remove event (called by app)
  - `button_event_peek()` - View event without removing
  - `button_event_has_pending()` - Check if events available
  - `button_event_get_count()` - Get number of pending events

### 3. GPIO Interrupt Handler (MCU-PERIPHERALS layer)

**File**: `src/mcu-peripherals/src/gpio.c`

Provides interrupt support for GPIO pins:

```c
bool hal_gpio_enable_interrupt(gpio_id_t id, 
                                hal_gpio_irq_edge_t edge,
                                hal_gpio_irq_callback_t callback);
```

**Edge types**:
- `HAL_GPIO_IRQ_RISING` - Trigger on 0 → 1
- `HAL_GPIO_IRQ_FALLING` - Trigger on 1 → 0  
- `HAL_GPIO_IRQ_BOTH` - Trigger on any change

### 4. ISR Callback (DRIVER layer)

**File**: `src/driver/src/actuator_driver.c`

The `button_gpio_isr_callback()` function is called when a button interrupt occurs:

1. Determines which button triggered (START, STOP, MODE)
2. Determines event type (PRESSED or RELEASED)
3. Gets current timestamp
4. Pushes event to circular buffer

### 5. Event Processing (APP layer)

**File**: `src/app/src/app_hmi.c`

The application processes events in a loop:

```c
void app_hmi_run(void)
{
  // Process all pending button events
  button_event_t event;
  while (hmi_control_get_button_event(&event)) {
    process_button_event(&event);
  }
  
  // Update LED patterns, etc.
  update_led_blink();
}
```

## Event Flow

### 1. Button Press

```
User presses button
    │
    ▼
GPIO hardware detects edge
    │
    ▼
MCU triggers interrupt (EXTIx_IRQHandler)
    │
    ▼
hal_gpio_irq_handler() called
    │
    ▼
Registered callback: button_gpio_isr_callback()
    │
    ▼
button_event_push() - adds to buffer
    │
    ▼
ISR returns
```

### 2. Event Processing

```
Application calls app_hmi_run()
    │
    ▼
Calls hmi_control_get_button_event()
    │
    ▼
Calls button_event_pop() in DRIVER
    │
    ▼
Returns event from circular buffer
    │
    ▼
process_button_event() handles the event
    │
    ▼
Executes action (turn on LED, clear alarm, etc.)
```

## Advantages Over Polling

### Polling Method (Old)
- ❌ Must call read function periodically
- ❌ Can miss fast button presses between polls
- ❌ Wastes CPU cycles checking when nothing changed
- ❌ Needs debounce logic in multiple places
- ❌ No timestamp information

### Interrupt-Based (New)
- ✅ Events captured immediately when they occur
- ✅ No missed events (unless buffer overflow)
- ✅ CPU only works when events happen
- ✅ Centralized debounce logic possible
- ✅ Accurate timestamp for each event
- ✅ Can analyze event patterns (double-click, long-press)

## Usage Example

### Initialize System

```c
// In board_init() or similar
if (!actuator_driver_init_button_interrupts()) {
  return false;
}
```

### Process Events

```c
void app_hmi_run(void)
{
  button_event_t event;
  
  // Process all pending events
  while (hmi_control_get_button_event(&event)) {
    switch (event.button_id) {
      case 0:  // START button
        if (event.event_type == BUTTON_EVENT_PRESSED) {
          start_system();
        }
        break;
        
      case 1:  // STOP button
        if (event.event_type == BUTTON_EVENT_PRESSED) {
          stop_system();
        }
        break;
        
      case 2:  // MODE button
        if (event.event_type == BUTTON_EVENT_PRESSED) {
          toggle_mode();
        }
        break;
    }
  }
}
```

### Check for Pending Events

```c
if (hmi_control_has_pending_events()) {
  // Process urgently
  app_hmi_run();
}
```

## Configuration

### Buffer Size

Edit `src/driver/src/button_event_driver.c`:

```c
#define BUTTON_EVENT_BUFFER_SIZE 16  // Must be power of 2
```

### Button Mapping

Edit `src/driver/src/actuator_driver.c`:

```c
static void button_gpio_isr_callback(gpio_id_t gpio_id, bool pin_state)
{
  uint8_t button_id = 0;
  if (gpio_id == GPIO_ID_BUTTON_START) {
    button_id = 0;
  } else if (gpio_id == GPIO_ID_BUTTON_STOP) {
    button_id = 1;
  } else if (gpio_id == GPIO_ID_BUTTON_MODE) {
    button_id = 2;
  }
  // ...
}
```

## Real Hardware Integration

### Silicon Labs (EFM32/EFR32)

```c
// In gpio.c
void GPIO_ODD_IRQHandler(void)
{
  uint32_t flags = GPIO_IntGet();
  GPIO_IntClear(flags);
  
  // Determine which GPIO triggered
  if (flags & (1 << pin)) {
    hal_gpio_irq_handler(gpio_id);
  }
}
```

### STM32

```c
// In gpio.c
void EXTI0_IRQHandler(void)
{
  if (EXTI_GetITStatus(EXTI_Line0) != RESET) {
    hal_gpio_irq_handler(GPIO_ID_BUTTON_START);
    EXTI_ClearITPendingBit(EXTI_Line0);
  }
}
```

### NXP (Kinetis)

```c
// In gpio.c
void PORTB_IRQHandler(void)
{
  uint32_t isfr = PORTB->ISFR;
  PORTB->ISFR = isfr;  // Clear flags
  
  // Process interrupt
  hal_gpio_irq_handler(gpio_id);
}
```

## Simulation Mode

In simulation mode (with `-DSIMULATION`), the interrupts are simulated. Real hardware would have actual ISR vectors.

To simulate a button press:

```c
// Manually trigger ISR (for testing)
hal_gpio_irq_handler(GPIO_ID_BUTTON_START);
```

## Thread Safety

The circular buffer is designed for single-producer (ISR) and single-consumer (app) pattern:

- **Producer (ISR)**: Only modifies `head` pointer and `count`
- **Consumer (App)**: Only modifies `tail` pointer and `count`
- **Volatile**: Head, tail, and count are volatile for thread safety

For multi-threaded systems, add mutex protection around buffer operations.

## Performance Considerations

### Memory Usage
- **Static allocation**: No dynamic memory (good for embedded)
- **16 events × 12 bytes** = 192 bytes for buffer

### Latency
- **ISR to buffer**: < 10 microseconds (typical)
- **Buffer to app**: Depends on polling frequency
- **Total latency**: Usually < 1 millisecond

### CPU Usage
- **ISR overhead**: Minimal (only when button pressed)
- **Polling overhead**: Zero (event-driven)

## Troubleshooting

### Events Not Captured
- Check that `actuator_driver_init_button_interrupts()` was called
- Verify GPIO interrupts are enabled in hardware
- Check ISR priority and nesting configuration

### Events Dropped (Buffer Overflow)
- Increase `BUTTON_EVENT_BUFFER_SIZE`
- Process events more frequently in app_hmi_run()
- Check for ISR storms (debounce issue)

### Wrong Button Mapping
- Verify GPIO_ID mapping in `button_gpio_isr_callback()`
- Check GPIO initialization in `mcu_peripheral_init()`

## Future Enhancements

Possible improvements to the system:

1. **Hardware Debouncing**: Add timer-based debounce in ISR
2. **Long-Press Detection**: Track hold time in ISR
3. **Double-Click Detection**: Analyze event timing
4. **Priority Events**: Separate high-priority event queue
5. **Event Filtering**: Ignore duplicate events within time window
6. **Statistics**: Track event rate, buffer usage, drops

## References

- [docs/4-layer-architecture.md](4-layer-architecture.md) - Overall architecture
- [docs/layer_rules.md](layer_rules.md) - Layer dependency rules
- `src/driver/inc/driver.h` - Event structure definitions
- `src/driver/src/button_event_driver.c` - Circular buffer implementation
