/**
 * @file pwm.h
 * @brief PWM generation and timing control
 * 
 * This module manages:
 * - Timer2 for high-frequency PWM generation (~18kHz @ 16MHz, ~11kHz @ 10MHz)
 * - Duty cycle control with 16-bit precision
 * - Complementary PWM for high-side/low-side FET pairs
 * - Dead-time insertion to prevent shoot-through
 * 
 * PWM Implementation:
 * - Timer2 runs at full CPU clock (F_CPU)
 * - Software extends Timer2 to 16-bit via tcnt2h
 * - Duty cycle range is POWER_RANGE ticks
 * - Actual PWM frequency = F_CPU / POWER_RANGE
 * 
 * @author C Port 2025
 */

#ifndef PWM_H
#define PWM_H

#include <stdint.h>
#include <stdbool.h>
#include "types.h"

/*******************************************************************************
 * PWM INITIALIZATION
 ******************************************************************************/

/**
 * Initialize PWM subsystem
 * - Configures Timer2 for fast PWM mode
 * - Sets up Timer2 overflow interrupt
 * - Initializes duty cycle to minimum
 * - Enables PWM output compare interrupts
 */
void pwm_init(void);

/**
 * Enable PWM output
 * Turns on FET switching at configured duty cycle
 * 
 * @param state Pointer to ESC runtime state
 */
void pwm_enable(esc_state_t *state);

/**
 * Disable PWM output
 * Stops all FET switching, motor coasts
 * 
 * @param state Pointer to ESC runtime state
 */
void pwm_disable(esc_state_t *state);

/*******************************************************************************
 * DUTY CYCLE CONTROL
 ******************************************************************************/

/**
 * Set PWM duty cycle
 * Updates on-time and off-time for next PWM cycle
 * Handles 16-bit duty with one's complement for efficient compare
 * 
 * @param state Pointer to ESC runtime state
 * @param duty Desired duty cycle (0 to POWER_RANGE-1)
 */
void pwm_set_duty(esc_state_t *state, uint16_t duty);

/**
 * Get current PWM duty cycle
 * 
 * @param state Pointer to ESC runtime state
 * @return Current duty cycle value
 */
uint16_t pwm_get_duty(const esc_state_t *state);

/**
 * Gradually ramp duty cycle to target
 * Prevents sudden current spikes by limiting duty change rate
 * Used when SLOW_THROTTLE is enabled
 * 
 * @param state Pointer to ESC runtime state
 * @param target Target duty cycle
 * @param max_step Maximum change per call
 */
void pwm_ramp_duty(esc_state_t *state, uint16_t target, uint16_t max_step);

/**
 * Set maximum duty cycle limit
 * Caps duty at specified level regardless of throttle input
 * Used for startup power limiting and battery protection
 * 
 * @param state Pointer to ESC runtime state
 * @param limit Maximum duty cycle (0 to POWER_RANGE-1)
 */
void pwm_set_duty_limit(esc_state_t *state, uint16_t limit);

/*******************************************************************************
 * PWM INTERRUPT HANDLERS
 * These are called from the interrupt service routines
 ******************************************************************************/

/**
 * PWM ON interrupt handler
 * Called when duty cycle ON period should start
 * Turns on appropriate FETs based on current commutation step
 * 
 * @param state Pointer to ESC runtime state
 */
void pwm_on_interrupt(esc_state_t *state);

/**
 * PWM OFF interrupt handler
 * Called when duty cycle OFF period should start
 * Turns off PWM FETs (or applies complementary PWM if enabled)
 * 
 * @param state Pointer to ESC runtime state
 */
void pwm_off_interrupt(esc_state_t *state);

/**
 * Timer2 overflow interrupt handler
 * Increments software high byte (tcnt2h)
 * Handles 16-bit PWM timing
 */
void pwm_timer2_overflow(esc_state_t *state);

/*******************************************************************************
 * COMPLEMENTARY PWM (optional, board-dependent)
 ******************************************************************************/

#if COMP_PWM

/**
 * Apply complementary PWM
 * During PWM OFF time, briefly turn on opposite FET
 * Requires careful dead-time management to prevent shoot-through
 * 
 * @param state Pointer to ESC runtime state
 */
void pwm_apply_complementary(esc_state_t *state);

/**
 * Insert dead time delay
 * Ensures both FETs are never on simultaneously
 * Delay in CPU clock cycles
 * 
 * @param cycles Number of CPU cycles to delay
 */
static inline void pwm_dead_time_delay(uint8_t cycles) {
    /* Use inline assembly for precise cycle-accurate delay */
    while (cycles--) {
        __asm__ __volatile__ ("nop");
    }
}

#endif /* COMP_PWM */

/*******************************************************************************
 * PWM FREQUENCY MANAGEMENT
 ******************************************************************************/

/**
 * Calculate actual PWM frequency
 * Returns approximate PWM frequency in Hz
 * 
 * @return PWM frequency in Hz
 */
static inline uint32_t pwm_get_frequency(void) {
    return (F_CPU / POWER_RANGE);
}

/**
 * Calculate PWM period in microseconds
 * 
 * @return PWM period in microseconds
 */
static inline uint16_t pwm_get_period_us(void) {
    return (uint16_t)((POWER_RANGE * 1000000UL) / F_CPU);
}

#endif /* PWM_H */
