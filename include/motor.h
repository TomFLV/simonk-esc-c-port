/**
 * @file motor.h
 * @brief BLDC motor control and commutation
 * 
 * This module implements the core 6-step commutation logic for BLDC motors:
 * - Commutation sequencing
 * - Zero-crossing detection via BEMF sensing
 * - Startup ramp control
 * - Speed/timing management
 * - Power limiting based on RPM
 * 
 * @author C Port 2025
 */

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "types.h"

/*******************************************************************************
 * COMMUTATION CONTROL
 ******************************************************************************/

/**
 * Perform one commutation step
 * Advances to the next electrical position and energizes appropriate FETs
 * Updates commutation timing and calculates next transition point
 * 
 * @param state Pointer to ESC runtime state
 */
void motor_commutate(esc_state_t *state);

/**
 * Set FET states for current commutation step
 * Activates correct high-side and low-side FETs based on com_step
 * Leaves third phase floating for BEMF sensing
 * 
 * @param step Current commutation step (0-5)
 * @param pwm_on true to enable PWM, false for all FETs off
 */
void motor_set_fet_state(commutation_step_t step, bool pwm_on);

/**
 * Turn off all FETs immediately
 * Used for emergency stop, braking, and during commutation transitions
 */
void motor_all_fets_off(void);

/**
 * Apply motor braking
 * Short all three phases through low-side FETs
 * Brake strength controlled by PWM duty cycle
 * 
 * @param brake_power Brake strength (0-MAX_POWER)
 */
void motor_brake(uint16_t brake_power);

/*******************************************************************************
 * ZERO-CROSSING DETECTION
 ******************************************************************************/

/**
 * Wait for zero-crossing on floating phase
 * Monitors BEMF voltage on the non-energized phase
 * Returns when voltage crosses the virtual neutral point
 * 
 * @param state Pointer to ESC runtime state
 * @param timeout Maximum time to wait in timer ticks
 * @return true if zero-crossing detected, false if timeout
 */
bool motor_wait_for_zc(esc_state_t *state, uint16_t timeout);

/**
 * Setup BEMF comparator for current phase
 * Configures ADC multiplexer to monitor the floating phase
 * Sets comparator edge detection based on motor direction
 * 
 * @param step Current commutation step
 * @param reverse true for reverse rotation
 */
void motor_setup_zc_detection(commutation_step_t step, bool reverse);

/**
 * Read BEMF voltage on floating phase
 * Uses ADC to sample back-EMF voltage
 * 
 * @param step Current commutation step (determines which phase to read)
 * @return ADC value (0-1023)
 */
uint16_t motor_read_bemf(commutation_step_t step);

/*******************************************************************************
 * STARTUP CONTROL
 ******************************************************************************/

/**
 * Initialize motor startup sequence
 * Resets startup counters and sets initial commutation delay
 * 
 * @param state Pointer to ESC runtime state
 */
void motor_init_startup(esc_state_t *state);

/**
 * Perform startup commutation
 * Uses open-loop timing with gradual speed increase
 * No BEMF sensing until motor is spinning fast enough
 * 
 * @param state Pointer to ESC runtime state
 * @return true if startup successful, false if timeout/failure
 */
bool motor_startup_commutate(esc_state_t *state);

/**
 * Check if ready to transition from startup to running
 * Verifies stable rotation with sufficient good commutation cycles
 * 
 * @param state Pointer to ESC runtime state
 * @return true if ready for closed-loop control
 */
bool motor_is_startup_complete(esc_state_t *state);

/**
 * Update startup timing delay
 * Gradually decreases delay between commutations to spin up motor
 * 
 * @param state Pointer to ESC runtime state
 */
void motor_update_startup_delay(esc_state_t *state);

/*******************************************************************************
 * TIMING AND SPEED CONTROL
 ******************************************************************************/

/**
 * Calculate commutation timing from zero-crossing
 * Measures time between commutations to determine motor speed
 * Uses 24-bit precision for wide speed range support
 * 
 * @param state Pointer to ESC runtime state
 */
void motor_calculate_timing(esc_state_t *state);

/**
 * Apply motor advance timing
 * Commutates earlier than zero-crossing for better efficiency
 * Advance angle set by MOTOR_ADVANCE configuration
 * 
 * @param timing Current commutation period
 * @return Advanced timing value
 */
uint24_t motor_apply_advance(uint24_t timing);

/**
 * Get power limit based on current motor speed
 * Prevents excessive current at low RPM
 * Gradually increases power ceiling as motor accelerates
 * 
 * @param timing Current commutation timing (lower = faster)
 * @return Maximum allowed power level
 */
uint16_t motor_get_power_limit(uint24_t timing);

/**
 * Update timing-based duty cycle limit
 * Adjusts maximum duty cycle based on motor speed
 * Prevents overcurrent during acceleration
 * 
 * @param state Pointer to ESC runtime state
 */
void motor_update_timing_duty(esc_state_t *state);

/*******************************************************************************
 * DIRECTION CONTROL
 ******************************************************************************/

/**
 * Set motor rotation direction
 * Changes commutation sequence to reverse motor
 * 
 * @param state Pointer to ESC runtime state
 * @param reverse true for reverse, false for forward
 */
void motor_set_direction(esc_state_t *state, bool reverse);

/**
 * Get next commutation step
 * Returns next step in sequence based on current direction
 * 
 * @param current Current commutation step
 * @param reverse true for reverse rotation
 * @return Next commutation step (0-5)
 */
commutation_step_t motor_get_next_step(commutation_step_t current, bool reverse);

/**
 * Get previous commutation step
 * Returns previous step in sequence based on current direction
 * 
 * @param current Current commutation step
 * @param reverse true for reverse rotation
 * @return Previous commutation step (0-5)
 */
commutation_step_t motor_get_prev_step(commutation_step_t current, bool reverse);

#endif /* MOTOR_H */
