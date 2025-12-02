/**
 * @file rcp.h
 * @brief RC pulse input processing
 * 
 * This module handles RC (Radio Control) pulse width input:
 * - Pulse width measurement via INT0 or ICP (Input Capture)
 * - Pulse validation and filtering
 * - Conversion to throttle/power values
 * - Support for standard and oneshot125 protocols
 * - Timeout detection and signal loss handling
 * 
 * Supported input modes:
 * - Standard PWM: 1000-2000µs (can be calibrated)
 * - Oneshot125: 125-250µs (1/8th of standard)
 * - RC Car mode: reverse/neutral/forward
 * 
 * @author C Port 2025
 */

#ifndef RCP_H
#define RCP_H

#include <stdint.h>
#include <stdbool.h>
#include "types.h"

/*******************************************************************************
 * RC PULSE INPUT INITIALIZATION
 ******************************************************************************/

/**
 * Initialize RC pulse input subsystem
 * - Configures INT0 or ICP based on USE_INT0/USE_ICP
 * - Sets up edge detection
 * - Enables interrupts
 * - Initializes timeout counters
 */
void rcp_init(void);

/**
 * Configure external interrupt for RC input
 * Sets INT0 or ICP to trigger on rising/falling edges
 */
void rcp_setup_interrupt(void);

/*******************************************************************************
 * PULSE MEASUREMENT
 ******************************************************************************/

/**
 * Process RC pulse edge interrupt
 * Called from INT0 or ICP ISR
 * - Measures pulse width using Timer1
 * - Validates pulse is within acceptable range
 * - Converts to throttle value
 * - Updates rx_throttle in state
 * 
 * @param state Pointer to ESC runtime state
 * @param is_rising true if rising edge, false if falling edge
 */
void rcp_process_edge(esc_state_t *state, bool is_rising);

/**
 * Validate RC pulse width
 * Checks if pulse is within MIN_RC_PULS to MAX_RC_PULS range
 * Detects and flags corrupted/noisy signals
 * 
 * @param pulse_width Measured pulse width in microseconds
 * @return true if valid, false if out of range
 */
bool rcp_validate_pulse(uint16_t pulse_width);

/**
 * Convert RC pulse to throttle value
 * Applies calibration scaling and deadband
 * Handles oneshot125 alias mode
 * 
 * @param state Pointer to ESC runtime state  
 * @param pulse_width Raw pulse width in CPU clock cycles
 * @return Scaled throttle value (0 to POWER_RANGE)
 */
uint16_t rcp_pulse_to_throttle(esc_state_t *state, uint16_t pulse_width);

/*******************************************************************************
 * SIGNAL MONITORING
 ******************************************************************************/

/**
 * Update RC timeout counter
 * Called periodically (typically from main loop)
 * Increments timeout counter when no new pulse received
 * Triggers signal loss handling after RCP_TOT periods
 * 
 * @param state Pointer to ESC runtime state
 */
void rcp_update_timeout(esc_state_t *state);

/**
 * Check if RC signal is present
 * Returns true if valid pulses being received
 * 
 * @param state Pointer to ESC runtime state
 * @return true if signal present, false if lost
 */
bool rcp_has_signal(const esc_state_t *state);

/**
 * Reset RC timeout counter
 * Called when valid pulse is received
 * 
 * @param state Pointer to ESC runtime state
 */
void rcp_reset_timeout(esc_state_t *state);

/*******************************************************************************
 * THROTTLE EVALUATION
 ******************************************************************************/

/**
 * Evaluate RC input and update motor duty
 * Main throttle processing function:
 * - Scales RC input to duty cycle
 * - Applies deadband
 * - Handles reverse mode if enabled
 * - Checks for arming conditions
 * - Detects brake commands
 * 
 * @param state Pointer to ESC runtime state
 */
void rcp_evaluate_throttle(esc_state_t *state);

/**
 * Check if motor should be armed
 * Verifies throttle is at or below arming threshold
 * 
 * @param state Pointer to ESC runtime state
 * @return true if arming conditions met
 */
bool rcp_is_armed(const esc_state_t *state);

/**
 * Check if motor should be disarmed
 * Detects conditions requiring motor shutdown
 * 
 * @param state Pointer to ESC runtime state
 * @return true if disarm required
 */
bool rcp_should_disarm(const esc_state_t *state);

/*******************************************************************************
 * RC CAR MODE (if RC_PULS_REVERSE enabled)
 ******************************************************************************/

#if RC_PULS_REVERSE

/**
 * Detect forward/reverse/neutral in RC car mode
 * Interprets pulse position relative to neutral
 * 
 * @param state Pointer to ESC runtime state
 * @param pulse Current pulse width
 * @return 1=forward, -1=reverse, 0=neutral
 */
int8_t rcp_get_direction(const esc_state_t *state, uint16_t pulse);

/**
 * Apply neutral deadband
 * Prevents motor from twitching at neutral stick
 * 
 * @param value Input value
 * @param deadband Deadband width
 * @return Value with deadband applied
 */
int16_t rcp_apply_deadband(int16_t value, uint16_t deadband);

#endif /* RC_PULS_REVERSE */

/*******************************************************************************
 * ONESHOT125 SUPPORT
 ******************************************************************************/

/**
 * Detect oneshot125 mode automatically
 * If pulse widths consistently < 300µs, enable alias mode
 * 
 * @param state Pointer to ESC runtime state
 * @param pulse_width Current pulse width in µs
 */
void rcp_detect_oneshot(esc_state_t *state, uint16_t pulse_width);

/**
 * Apply oneshot125 alias shift
 * Multiplies pulse width by 8 to convert 125-250µs to 1000-2000µs
 * 
 * @param pulse Pulse width in clock cycles
 * @return Shifted pulse width
 */
static inline uint16_t rcp_apply_alias_shift(uint16_t pulse) {
    return (pulse << RCP_ALIAS_SHIFT);
}

/*******************************************************************************
 * FIXED-POINT SCALING
 ******************************************************************************/

/**
 * Multiply by 16.16 fixed-point value
 * High-precision multiplication for RC pulse scaling
 * Input is 24-bit, multiplied by 16.16 fixed-point
 * 
 * @param value 24-bit input value
 * @param scale 16.16 fixed-point multiplier
 * @return Scaled result (32-bit intermediate, returns 16-bit)
 */
uint16_t rcp_fixed_multiply(uint24_t value, fixed_16_16_t scale);

/**
 * Calculate 16.16 scaling factor
 * Creates fixed-point multiplier to scale input range to output range
 * 
 * @param input_range Input range (e.g., 800µs = full-stop to full throttle)
 * @param output_range Output range (typically POWER_RANGE)
 * @return 16.16 fixed-point scale factor
 */
fixed_16_16_t rcp_calculate_scale(uint16_t input_range, uint16_t output_range);

#endif /* RCP_H */
