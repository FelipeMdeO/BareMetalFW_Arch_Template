# Coding Standard - Barr C Coding Standard 2018

This project follows the **Barr C Coding Standard** for embedded systems development.

## Overview

The Barr C Coding Standard is specifically designed for embedded C programming, emphasizing:
- Code safety and reliability
- Readability and maintainability
- Consistency across the codebase
- Prevention of common errors

## Key Rules Applied

### Indentation (Rule 2.1) - **MODIFIED**
- **2 spaces** per indentation level (**Project deviation: Barr standard specifies 4 spaces**)
- **Never use tabs** - always spaces
- Consistent indentation for nested blocks

> **Note:** This project uses 2-space indentation instead of the Barr standard's 4 spaces for increased code density while maintaining readability. All other Barr rules are followed.

### Line Length (Rule 2.3)
- **80 characters maximum** per line
- Improves readability on various displays
- Makes side-by-side code comparison easier

### Braces (Rule 3.1)
- Opening brace on **same line** for control statements (`if`, `while`, `for`)
- Opening brace on **new line** for functions, structs, enums
- Always use braces, even for single-statement blocks

**Example:**
```c
// Function - brace on new line
void my_function(void)
{
    // Control statement - brace on same line
    if (condition) {
        do_something();
    }
}
```

### Pointer Declarations (Rule 4.3)
- Asterisk aligned with the **type** (left-aligned)
- Example: `uint8_t* ptr;` not `uint8_t *ptr;`

### Comments
- Use `//` for single-line comments
- Use `/* */` for multi-line comments
- Minimum 2 spaces before trailing comments

### Function Formatting
- Never allow short functions on a single line
- Function parameters aligned when breaking across lines
- Return type on same line as function name

## Automated Formatting

This project uses `clang-format` with the Barr C Coding Standard configuration.

### Format all files:
```bash
make format
```

### Configuration file:
The formatting rules are defined in `.clang-format` at the project root.

## Naming Conventions

Following embedded systems best practices:

### Variables
- `snake_case` for local variables: `int sensor_value;`
- `snake_case` for global variables with prefix: `g_system_state`

### Functions
- `snake_case`: `void read_sensor(void);`
- Layer prefix for organization: `app_manager_init()`, `hal_gpio_set_pin()`

### Types
- `snake_case_t` suffix: `typedef struct { ... } sensor_data_t;`
- Enum names: `ENUM_VALUE_NAME` (uppercase)

### Constants and Macros
- `UPPER_CASE`: `#define MAX_BUFFER_SIZE 128`

## Layer-Specific Guidelines

### APP Layer
- High-level business logic
- Coordinate between modules
- Never access hardware directly

### CONTROL Layer
- Implement control algorithms
- Process data from sensors
- Bridge between APP and DRIVER

### DRIVER Layer
- Abstract hardware devices
- Provide high-level interface
- Handle device-specific protocols

### MCU-PERIPHERALS Layer
- Low-level hardware abstraction
- Direct register access
- Vendor HAL wrappers

## Reference

Full standard available at: https://barrgroup.com/embedded-systems/books/embedded-c-coding-standard

Reference document: `docs/barr_c_coding_standard_2018.pdf`
