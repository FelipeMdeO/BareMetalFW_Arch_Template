# Button Event System - Visual Diagrams

## System Overview

```
┌─────────────────────────────────────────────────────────────────────┐
│                         USER INTERACTION                             │
│                         (Button Press)                               │
└──────────────────────────────┬──────────────────────────────────────┘
                               │
                               ▼ Hardware Signal
┌─────────────────────────────────────────────────────────────────────┐
│ MCU-PERIPHERALS Layer                                                │
│ ┌─────────────────────────────────────────────────────────────────┐ │
│ │ GPIO Hardware                                                    │ │
│ │  • Detects edge (0→1 or 1→0)                                    │ │
│ │  • Triggers interrupt (EXTIx_IRQHandler)                        │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
│                              │                                       │
│ ┌────────────────────────────▼────────────────────────────────────┐ │
│ │ hal_gpio_irq_handler()                                          │ │
│ │  • Checks interrupt edge type                                   │ │
│ │  • Calls registered callback                                    │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
└──────────────────────────────┼──────────────────────────────────────┘
                               │ Callback Invocation
┌──────────────────────────────▼──────────────────────────────────────┐
│ DRIVER Layer                                                         │
│ ┌─────────────────────────────────────────────────────────────────┐ │
│ │ button_gpio_isr_callback()                                      │ │
│ │  • Maps GPIO_ID → Button ID                                     │ │
│ │  • Determines event type (PRESSED/RELEASED)                     │ │
│ │  • Gets timestamp                                               │ │
│ │  • Creates button_event_t                                       │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
│                              │                                       │
│ ┌────────────────────────────▼────────────────────────────────────┐ │
│ │ Circular Event Buffer (button_event_driver.c)                  │ │
│ │ ┌──────────────────────────────────────────────────────────┐   │ │
│ │ │ [Event 0] [Event 1] [Event 2] ... [Event 15]            │   │ │
│ │ │    ▲                                      ▲               │   │ │
│ │ │   tail (read)                           head (write)      │   │ │
│ │ └──────────────────────────────────────────────────────────┘   │ │
│ │  • Thread-safe circular buffer                                  │ │
│ │  • ISR writes at head                                           │ │
│ │  • App reads at tail                                            │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
└──────────────────────────────┼──────────────────────────────────────┘
                               │ button_event_pop()
┌──────────────────────────────▼──────────────────────────────────────┐
│ CONTROL Layer                                                        │
│ ┌─────────────────────────────────────────────────────────────────┐ │
│ │ hmi_control_get_button_event()                                  │ │
│ │  • Interface between APP and DRIVER                             │ │
│ │  • Wraps button_event_pop()                                     │ │
│ │  • Returns button_event_t                                       │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
└──────────────────────────────┼──────────────────────────────────────┘
                               │ Event Retrieved
┌──────────────────────────────▼──────────────────────────────────────┐
│ APP Layer                                                            │
│ ┌─────────────────────────────────────────────────────────────────┐ │
│ │ app_hmi_run()                                                   │ │
│ │  • Calls hmi_control_get_button_event() in loop                 │ │
│ │  • Processes each event with process_button_event()             │ │
│ └────────────────────────────┬────────────────────────────────────┘ │
│                              │                                       │
│ ┌────────────────────────────▼────────────────────────────────────┐ │
│ │ process_button_event()                                          │ │
│ │  • Switch on button_id (START, STOP, MODE)                      │ │
│ │  • Execute action based on event_type                           │ │
│ │  • Update system state                                          │ │
│ └─────────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────────┘
```

## Event Structure Layout

```
button_event_t (12 bytes total)
┌────────────────────────────────────────────────────────────┐
│ button_id           │ uint8_t  │ 1 byte  │ Which button   │
├────────────────────────────────────────────────────────────┤
│ event_type          │ enum     │ 1 byte  │ PRESSED/RELEAS │
├────────────────────────────────────────────────────────────┤
│ previous_state      │ uint8_t  │ 1 byte  │ Old state 0/1  │
├────────────────────────────────────────────────────────────┤
│ current_state       │ uint8_t  │ 1 byte  │ New state 0/1  │
├────────────────────────────────────────────────────────────┤
│ timestamp_ms        │ uint32_t │ 4 bytes │ Event time     │
├────────────────────────────────────────────────────────────┤
│ pending             │ bool     │ 1 byte  │ Needs reading  │
└────────────────────────────────────────────────────────────┘
```

## Circular Buffer Operation

### Initial State (Empty)
```
Buffer: [ ] [ ] [ ] [ ] [ ] [ ] [ ] [ ]
         ▲
       head/tail (0)
       count = 0
```

### After 3 Events Pushed (ISR)
```
Buffer: [E0][E1][E2][ ] [ ] [ ] [ ] [ ]
         ▲           ▲
        tail       head (3)
                   count = 3
```

### After 1 Event Popped (App)
```
Buffer: [E0][E1][E2][ ] [ ] [ ] [ ] [ ]
             ▲       ▲
            tail   head (3)
                   count = 2
```

### After Wraparound
```
Buffer: [E8][E1][E2][E3][E4][E5][E6][E7]
             ▲                       ▲
            tail                   head (0)
                                   count = 8
```

### Buffer Full (16 events)
```
Buffer: [E0][E1][E2][E3][E4][E5][E6][E7][E8][E9][EA][EB][EC][ED][EE][EF]
         ▲                                                               ▲
        tail (0)                                                      head (16)
                                                                   count = 16
New events are DROPPED until space is available!
```

## Timing Diagram

```
Time →

Button:     ___╱‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾╲___
State:      0  1                     0

ISR:           ▲                     ▲
             PRESSED              RELEASED
               │                     │
               ▼                     ▼
Buffer:     [Event0: PRESSED]  [Event1: RELEASED]
            timestamp=100ms     timestamp=300ms

App Poll:                  ▲              ▲
                          │              │
                  Read Event0    Read Event1
                          │              │
                          ▼              ▼
Process:              Turn LED ON    Turn LED OFF
```

## State Machine per Button

```
┌─────────────────┐
│   RELEASED      │◄────┐
│  (state = 0)    │     │
└────────┬────────┘     │
         │              │
         │ Press        │ Release
         │ (ISR)        │ (ISR)
         │              │
         ▼              │
┌─────────────────┐     │
│    PRESSED      │─────┘
│  (state = 1)    │
└─────────────────┘

Events generated:
• 0 → 1: BUTTON_EVENT_PRESSED
• 1 → 0: BUTTON_EVENT_RELEASED

```

## Data Flow Layers

```
                APP Layer
                ┌────────────────────┐
                │ app_hmi_run()      │
                │  - Process events  │
                └──────────┬─────────┘
                           │ Get event
                           │
              CONTROL Layer
                ┌──────────▼─────────┐
                │ hmi_control_       │
                │  get_button_event()│
                └──────────┬─────────┘
                           │ Pop event
                           │
              DRIVER Layer
                ┌──────────▼─────────┐
                │ Circular Buffer    │
                │  - 16 events       │
                │  - Thread safe     │
                └──────────▲─────────┘
                           │ Push event
                           │
                ┌──────────┴─────────┐
                │ ISR Callback       │
                │  - Map GPIO→Button │
                └──────────▲─────────┘
                           │ Callback
                           │
         MCU-PERIPHERALS Layer
                ┌──────────┴─────────┐
                │ GPIO IRQ Handler   │
                │  - Edge detection  │
                └──────────▲─────────┘
                           │ Hardware IRQ
                           │
                    ┌──────┴──────┐
                    │   HARDWARE  │
                    └─────────────┘
```

## Interrupt Priority Example

```
Priority Level    |  Handler
─────────────────────────────────────
0 (Highest)      |  Critical System
1                |  High Priority Timer
2                |  GPIO Buttons ◄── Our ISR
3                |  UART
4                |  I2C
5 (Lowest)       |  Background Tasks

Preemption:
• Higher priority can interrupt lower
• Same priority cannot preempt
• Non-maskable interrupts always run
```

## Memory Map

```
RAM Layout (approximate)

┌──────────────────────────── High Memory
│
│  Application Stack
│  ↓ grows down
│
├────────────────────────────
│
│  Heap (unused in this project)
│
├────────────────────────────
│  Static Data / BSS
│  ├─ button_event_buffer
│  │   └─ buffer[16] (192 bytes)
│  ├─ gpio_irq_configs[8]
│  └─ hmi_ctx
│
├────────────────────────────
│  Initialized Data
│  └─ Const strings, etc.
│
└──────────────────────────── Low Memory
```

## Performance Metrics

```
Operation                      | Time (typical) | Notes
───────────────────────────────┼────────────────┼──────────────────
ISR Entry                      | 1-2 μs         | Context save
button_gpio_isr_callback()     | 2-5 μs         | Process event
button_event_push()            | 1-2 μs         | Add to buffer
ISR Exit                       | 1-2 μs         | Context restore
───────────────────────────────┼────────────────┼──────────────────
Total ISR Latency              | 5-11 μs        | Very fast!
───────────────────────────────┼────────────────┼──────────────────
button_event_pop()             | 0.5-1 μs       | Read from buffer
process_button_event()         | 10-50 μs       | Action dependent
───────────────────────────────┼────────────────┼──────────────────
End-to-End Latency             | < 1 ms         | Button to action
```

## Comparison: Polling vs Interrupts

### Polling (Old Method)

```
Main Loop:
  ┌──────────────────────────────┐
  │ Read Button 1                │ ← Wastes time
  │ Read Button 2                │ ← Wastes time
  │ Read Button 3                │ ← Wastes time
  │ Debounce logic               │
  │ Other tasks                  │
  └───────────┬──────────────────┘
              │
              └─── Loop @ 100Hz (10ms period)

Problems:
• CPU busy even when no button pressed
• Can miss fast press if between polls
• Debounce needs state machine
```

### Interrupt-Based (New Method)

```
Main Loop:
  ┌──────────────────────────────┐
  │ Check if events pending      │ ← Quick check
  │ If yes: Process events       │ ← Only when needed
  │ Other tasks                  │
  └───────────┬──────────────────┘
              │
              └─── Loop continues

ISR (only when button pressed):
  ┌──────────────────────────────┐
  │ Capture event                │ ← Instant
  │ Store in buffer              │ ← Fast
  │ Return                       │
  └──────────────────────────────┘

Benefits:
• CPU idle when no activity
• Never miss button press
• Centralized event handling
• Accurate timestamps
```

## Thread Safety Model

```
ISR (Producer)              |  Main Thread (Consumer)
────────────────────────────┼──────────────────────────
                            |
button_event_push()         |
  ├─ Write to buffer[head]  |
  ├─ Increment head         |  ← Only ISR modifies head
  └─ Increment count        |  ← Atomic operation
                            |
                            |  button_event_pop()
                            |    ├─ Read from buffer[tail]
                            |    ├─ Increment tail  ← Only app modifies tail
                            |    └─ Decrement count  ← Atomic operation
                            |

Key: head and tail never conflict!
• ISR writes at head, moves head forward
• App reads at tail, moves tail forward
• count is volatile for visibility
```

## Error Handling

```
┌─────────────────────────────────────────────────┐
│ Error Conditions                                │
└─────────────────────────────────────────────────┘

1. Buffer Overflow (count == BUFFER_SIZE)
   ├─ Action: Drop new event
   ├─ Warning: Print in simulation
   └─ Prevention: Increase buffer size or poll faster

2. NULL Pointer
   ├─ Action: Return false
   └─ Check: All public APIs validate pointers

3. Invalid Button ID
   ├─ Action: Ignore event
   └─ Check: Validate in callback

4. Interrupt Storm (too many events)
   ├─ Action: Buffer fills quickly
   ├─ Warning: Events dropped
   └─ Prevention: Hardware debounce

5. Uninitialized Buffer
   ├─ Action: Push/pop return false
   └─ Check: initialized flag
```
