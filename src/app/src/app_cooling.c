/******************************************************************************
 * @file  app_cooling.c
 * @brief   APP Layer - Cooling Management Module
 *
 * @layer   APP (Application Layer)
 *
 * @description
 *   Reads temperature data and manages PWM cooling control.
 *   Coordinates temperature monitoring and fan speed control.
 *
 *****************************************************************************/

#include "../../control/inc/control.h"  // APP can include CONTROL
#include "../inc/app.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/******************************************************************************
 * Private Data
 *****************************************************************************/

typedef struct
{
  int16_t current_temp;    // Current temperature (tenths of °C)
  int16_t target_temp;     // Target temperature
  uint8_t pwm_duty_cycle;  // PWM duty cycle (0-100%)
  bool cooling_active;     // Cooling active flag
  uint32_t sample_count;   // Temperature sample counter
} cooling_context_t;

static cooling_context_t cooling_ctx = {.current_temp = 250,  // 25.0 C
                                        .target_temp = 220,   // 22.0 C
                                        .pwm_duty_cycle = 0,
                                        .cooling_active = false,
                                        .sample_count = 0};

// PWM control thresholds
#define TEMP_HYSTERESIS 10  // 1.0°C hysteresis
#define PWM_MIN_DUTY 20     // Minimum fan speed 20%
#define PWM_MAX_DUTY 100    // Maximum fan speed 100%
#define COOLING_KP 5        // Proportional gain for PWM control

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/

static uint8_t calculate_pwm_duty(int16_t temp_error);

/******************************************************************************
 * Private Functions
 *****************************************************************************/

/**
 * @brief Calculate PWM duty cycle based on temperature error
 */
static uint8_t calculate_pwm_duty(int16_t temp_error)
{
  // Simple proportional control
  int32_t duty = (temp_error * COOLING_KP) / 10;

  if (duty < 0) {
    duty = 0;
  } else if (duty < PWM_MIN_DUTY && duty > 0) {
    duty = PWM_MIN_DUTY;  // Minimum fan speed to avoid stalling
  } else if (duty > PWM_MAX_DUTY) {
    duty = PWM_MAX_DUTY;
  }

  return (uint8_t) duty;
}

/******************************************************************************
 * Public Functions
 *****************************************************************************/

/**
 * @brief Initialize cooling management module
 */
bool app_cooling_init(void)
{
  // Initialize temperature control (CONTROL layer)
  if (!temperature_control_init()) {
    return false;
  }

  // Set initial setpoint
  temperature_control_set_setpoint(cooling_ctx.target_temp);
  temperature_control_set_mode(TEMP_CONTROL_MODE_COOLING);

  cooling_ctx.cooling_active = false;
  cooling_ctx.pwm_duty_cycle = 0;
  cooling_ctx.sample_count = 0;

  return true;
}

/**
 * @brief Read temperature and update PWM cooling
 */
void app_cooling_run(void)
{
  temp_control_status_t status;

  // Get temperature status from CONTROL layer
  if (temperature_control_get_status(&status)) {
    cooling_ctx.current_temp = status.current_temp;
    cooling_ctx.sample_count++;

    // Calculate temperature error
    int16_t temp_error = cooling_ctx.current_temp - cooling_ctx.target_temp;

    // Update PWM duty cycle based on temperature error
    if (temp_error > TEMP_HYSTERESIS) {
      // Temperature too high - activate cooling
      cooling_ctx.pwm_duty_cycle = calculate_pwm_duty(temp_error);
      cooling_ctx.cooling_active = true;

      // Apply cooling via CONTROL layer
      actuator_control_set_fan(true);

    } else if (temp_error < -TEMP_HYSTERESIS) {
      // Temperature too low - disable cooling
      cooling_ctx.pwm_duty_cycle = 0;
      cooling_ctx.cooling_active = false;

      actuator_control_set_fan(false);

    } else {
      // Within hysteresis - maintain current state
      // (prevent oscillation)
    }

    // Update temperature control algorithm
    temperature_control_update();
  }
}

/**
 * @brief Set target temperature for cooling
 */
void app_cooling_set_target(int16_t target_temp)
{
  cooling_ctx.target_temp = target_temp;

  // Update CONTROL layer setpoint
  temperature_control_set_setpoint(target_temp);
}

/**
 * @brief Get current cooling status
 */
bool app_cooling_get_status(app_cooling_status_t* status)
{
  if (status == NULL) {
    return false;
  }

  status->current_temp = cooling_ctx.current_temp;
  status->target_temp = cooling_ctx.target_temp;
  status->pwm_duty = cooling_ctx.pwm_duty_cycle;
  status->cooling_active = cooling_ctx.cooling_active;

  return true;
}

/**
 * @brief Get PWM duty cycle
 */
uint8_t app_cooling_get_pwm_duty(void)
{
  return cooling_ctx.pwm_duty_cycle;
}

/**
 * @brief Check if cooling is active
 */
bool app_cooling_is_active(void)
{
  return cooling_ctx.cooling_active;
}
