/******************************************************************************
 * @file  uart_driver.c
 * @brief   UART Driver Implementation
 * @layer   DRIVER (Device Drivers Layer)
 ******************************************************************************/

#include "../../mcu-peripherals/inc/mcu_hal.h"  // DRIVER can include MCU-PERIPHERALS
#include "../inc/driver.h"
#include <stddef.h>

/******************************************************************************
 * PRIVATE VARIABLES
 ******************************************************************************/

static uint8_t rx_buffer[UART_RX_BUFFER_SIZE];
static uint16_t rx_head = 0;
static uint16_t rx_tail = 0;

__attribute__((unused)) static uint8_t tx_buffer[UART_TX_BUFFER_SIZE];
__attribute__((unused)) static uint16_t tx_head = 0;
__attribute__((unused)) static uint16_t tx_tail = 0;

static uart_rx_callback_t rx_callback = NULL;
static bool uart_initialized = false;

/******************************************************************************
 * PUBLIC FUNCTIONS
 ******************************************************************************/

bool uart_driver_init(uart_baudrate_t baudrate)
{
  // Configure UART peripheral via MCU-PERIPHERALS
  hal_uart_baudrate_t hal_baud = (baudrate == UART_BAUDRATE_9600)
                                   ? HAL_UART_BAUDRATE_9600
                                   : HAL_UART_BAUDRATE_115200;

  bool success = hal_uart_init(hal_baud);
  if (!success) {
    return false;
  }

  // Initialize buffers
  rx_head = 0;
  rx_tail = 0;
  tx_head = 0;
  tx_tail = 0;

  uart_initialized = true;

  return true;
}

bool uart_driver_send_byte(uint8_t data)
{
  if (!uart_initialized) {
    return false;
  }

  // Transmit via MCU-PERIPHERALS
  hal_uart_transmit_byte(data);

  return true;
}

uint16_t uart_driver_send(const uint8_t* data, uint16_t length)
{
  if (!uart_initialized || data == NULL) {
    return 0;
  }

  uint16_t sent = 0;
  for (uint16_t i = 0; i < length; i++) {
    if (uart_driver_send_byte(data[i])) {
      sent++;
    } else {
      break;
    }
  }

  return sent;
}

uint16_t uart_driver_available(void)
{
  if (!uart_initialized) {
    return 0;
  }

  // Calculate available bytes in circular buffer
  if (rx_head >= rx_tail) {
    return rx_head - rx_tail;
  } else {
    return UART_RX_BUFFER_SIZE - rx_tail + rx_head;
  }
}

bool uart_driver_read_byte(uint8_t* data)
{
  if (!uart_initialized || data == NULL) {
    return false;
  }

  if (uart_driver_available() == 0) {
    return false;  // No data
  }

  // Read from circular buffer
  *data = rx_buffer[rx_tail];
  rx_tail = (rx_tail + 1) % UART_RX_BUFFER_SIZE;

  return true;
}

void uart_driver_register_rx_callback(uart_rx_callback_t callback)
{
  rx_callback = callback;
}

/**
 * @brief Function called by RX interrupt (simulated)
 * @note In real project, this would be an ISR (Interrupt Service Routine)
 */
void uart_driver_rx_isr(uint8_t received_byte)
{
  // Store in buffer
  rx_buffer[rx_head] = received_byte;
  rx_head = (rx_head + 1) % UART_RX_BUFFER_SIZE;

  // Call callback if registered
  if (rx_callback != NULL) {
    rx_callback(received_byte);
  }
}
