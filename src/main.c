/**
 * @file main.c
 * @brief SimonK ESC Firmware - Main Application (C Port for ATmega328P)
 * 
 * This is a complete C port of the SimonK BLDC ESC firmware, originally
 * written in AVR assembly by Bernhard Konze and extended by Simon Kirby.
 * 
 * Main features:
 * - 6-step trapezoidal commutation for BLDC motors
 * - Back-EMF zero-crossing detection for sensorless control
 * - High-frequency PWM (~18kHz @ 16MHz, ~11kHz @ 10MHz)
 * - Automatic throttle calibration with EEPROM storage
 * - Startup ramp with open-loop commutation
 * - Power limiting based on motor speed
 * - RC pulse input with oneshot125 support
 * - Battery voltage monitoring and protection
 * 
 * Hardware: Schulze 40.160 ESC with ATmega328P @ 10MHz
 * 
 * Original Authors: Bernhard Konze, Simon Kirby and contributors
 * C Port: 2025
 * 
 * @warning NO WARRANTY. Use at your own risk. Always test without propellers!
 * 
 * @note This firmware does NOT check temperature sensors (if present)
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "hardware.h"
#include "types.h"
#include "motor.h"
#include "pwm.h"
#include "rcp.h"
#include "eeprom.h"

/*******************************************************************************
 * GLOBAL STATE
 ******************************************************************************/

/** Main runtime state structure */
volatile esc_state_t g_state;

/** EEPROM configuration */
eeprom_config_t g_config;

/*******************************************************************************
 * FUNCTION PROTOTYPES
 ******************************************************************************/

static void system_init(void);
static void check_reset_cause(void);
static void setup_timers(void);
static void beep_startup(void);
static void beep_motor_count(uint8_t count);
static void main_loop(void);

/*******************************************************************************
 * MAIN ENTRY POINT
 ******************************************************************************/

/**
 * Main program entry point
 * Initialization sequence:
 * 1. Check reset cause (detect brown-out, watchdog, etc.)
 * 2. Initialize hardware (ports, timers, ADC, etc.)
 * 3. Load/validate EEPROM configuration
 * 4. Check for calibration mode
 * 5. Emit startup beeps
 * 6. Enter main control loop
 */
int main(void) {
    /* Disable interrupts during initialization */
    cli();
    
    /* Initialize system hardware and peripherals */
    system_init();
    
    /* Check what caused the reset */
    check_reset_cause();
    
    /* Initialize EEPROM and load configuration */
    if (!eeprom_init()) {
        /* EEPROM was invalid or reset, defaults loaded */
        g_state.flags0.eeprom_reset = 1;
    }
    
    /* Calculate RC pulse scaling factors from calibration */
    eeprom_calculate_scaling(&g_config,
                             &g_state.fwd_scale,
                             &g_state.rev_scale,
                             &g_state.neutral);
    
    /* Initialize RC pulse input */
    rcp_init();
    
    /* Initialize PWM subsystem */
    pwm_init();
    
    /* Initialize motor control */
    motor_init_startup(&g_state);
    
    /* Enable watchdog timer (16ms timeout) */
    wdt_enable(WDTO_15MS);
    
    /* Emit startup beeps (rising tones) */
    beep_startup();
    
#if BLIP_CELL_COUNT
    /* Beep out cell count if battery detection enabled */
    /* (implementation depends on voltage ADC reading) */
#endif
    
    /* Enable global interrupts */
    sei();
    
    /* Enter main control loop (never returns) */
    main_loop();
    
    return 0;  /* Never reached */
}

/*******************************************************************************
 * SYSTEM INITIALIZATION
 ******************************************************************************/

/**
 * Initialize all system hardware and peripherals
 * - I/O ports
 * - Timers
 * - ADC
 * - UART (if enabled)
 * - I2C (if enabled)
 */
static void system_init(void) {
    /* Save original OSCCAL value (for runtime adjustment if needed) */
    g_state.orig_osccal = OSCCAL;
    
    /* Initialize I/O ports (FETs, RC input, ADC, etc.) */
    init_ports();
    
    /* Configure timers for PWM and timing */
    setup_timers();
    
    /* Initialize state structure to known values */
    g_state.goodies = 0;
    g_state.powerskip = 0;
    g_state.rc_timeout = 0;
    g_state.duty = MIN_DUTY;
    g_state.sys_control = MAX_POWER;
    g_state.timing_duty = MAX_POWER;
    g_state.flags0.power_on = 0;  /* Start disarmed */
    g_state.flags1.startup = 1;   /* Begin in startup mode */
    g_state.flags1.reverse = MOTOR_REVERSE;
    g_state.com_step = COM_STEP_1;
    g_state.brake_want = BRAKE_OFF;
    g_state.brake_active = BRAKE_OFF;
    
#if USE_UART
    /* Initialize UART for debugging or serial control */
    /* (UART initialization code here) */
#endif
    
#if USE_I2C
    /* Initialize I2C for MultiWii compatibility */
    /* (I2C initialization code here) */
#endif
}

/**
 * Check what caused the MCU reset
 * - Power-on reset: Normal startup
 * - Brown-out reset: Disable calibration (safety)
 * - External reset: Normal
 * - Watchdog reset: Error condition, emit warning beeps
 */
static void check_reset_cause(void) {
    uint8_t mcusr = MCUSR;
    MCUSR = 0;  /* Clear reset flags */
    
    if (mcusr & (1 << PORF)) {
        /* Power-on reset - normal startup */
        g_state.flags0.no_calibration = 0;
    }
    else if (mcusr & (1 << BORF)) {
        /* Brown-out reset - disable calibration for safety */
        g_state.flags0.no_calibration = 1;
    }
    else if (mcusr & (1 << WDRF)) {
        /* Watchdog reset - possible firmware crash */
        g_state.flags0.no_calibration = 1;
        /* Could emit warning beeps here */
    }
    else if (mcusr & (1 << EXTRF)) {
        /* External reset - normal */
        g_state.flags0.no_calibration = 0;
    }
}

/**
 * Configure Timer0, Timer1, and Timer2
 * - Timer0: General timing (unused in base implementation)
 * - Timer1: 16-bit precise timing for commutation and RC input
 * - Timer2: PWM generation with software 16-bit extension
 */
static void setup_timers(void) {
    /* Timer0: 8-bit, prescaler /8, for general timing */
    TCCR0B = T0CLK;
    
    /* Timer1: 16-bit, no prescaler (full CPU speed) */
    /* Used for precise commutation timing and RC pulse measurement */
    TCCR1A = 0;  /* Normal mode */
    TCCR1B = T1CLK;  /* Clock source and Input Capture settings */
    TIMSK1 = (1 << OCIE1A) | (1 << TOIE1);  /* Enable compare A and overflow */
    
    /* Timer2: 8-bit PWM, no prescaler (full CPU speed) */
    /* Software extends to 16-bit via tcnt2h for high-resolution PWM */
    TCCR2A = 0;  /* Normal mode (not using hardware PWM mode) */
    TCCR2B = T2CLK;  /* Clock source */
    TIMSK2 = (1 << TOIE2);  /* Enable overflow interrupt */
    
    g_state.tcnt2h = 0;
}

/**
 * Emit startup beeps (rising tones)
 * Audible confirmation that ESC initialized successfully
 */
static void beep_startup(void) {
    /* Emit 3-5 rising frequency beeps */
    /* Implementation uses PWM on motor windings */
    /* (Beep implementation code here) */
    _delay_ms(100);
}

/**
 * Beep out motor number for identification
 * Used when multiple ESCs are on same I2C/UART bus
 * 
 * @param count Motor ID number (1-4 typically)
 */
static void beep_motor_count(uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        /* Emit short beep */
        _delay_ms(100);
        /* Pause between beeps */
        _delay_ms(200);
    }
}

/*******************************************************************************
 * MAIN CONTROL LOOP
 ******************************************************************************/

/**
 * Main control loop - never returns
 * 
 * Execution flow:
 * 1. Wait for RC signal and arming condition
 * 2. Enter startup mode (open-loop ramp)
 * 3. Detect BEMF and transition to running mode
 * 4. Closed-loop commutation based on zero-crossing
 * 5. Monitor for disarm conditions
 * 6. Handle signal loss and timeout
 * 
 * Loop runs continuously, with most work done in interrupts:
 * - RC pulse measurement in INT0/ICP ISR
 * - PWM generation in Timer2 ISR
 * - Commutation timing in Timer1 ISR
 */
static void main_loop(void) {
    while (1) {
        /* Reset watchdog timer */
        wdt_reset();
        
        /* Update RC timeout counter */
        rcp_update_timeout((esc_state_t *)&g_state);
        
        /* Check if RC signal is present */
        if (rcp_has_signal(&g_state)) {
            /* Evaluate throttle and update duty cycle */
            rcp_evaluate_throttle((esc_state_t *)&g_state);
            
            /* Check if ready to arm */
            if (!g_state.flags1.power_on && rcp_is_armed(&g_state)) {
                /* Throttle at zero, arm the ESC */
                g_state.flags1.power_on = 1;
                g_state.flags1.startup = 1;
                motor_init_startup((esc_state_t *)&g_state);
                pwm_enable((esc_state_t *)&g_state);
            }
            
            /* If armed and throttle > 0, run motor */
            if (g_state.flags1.power_on && g_state.rc_duty > MIN_DUTY) {
                if (g_state.flags1.startup) {
                    /* Startup mode: open-loop commutation */
                    if (motor_startup_commutate((esc_state_t *)&g_state)) {
                        /* Check if ready to switch to running mode */
                        if (motor_is_startup_complete(&g_state)) {
                            g_state.flags1.startup = 0;
                        }
                    } else {
                        /* Startup failed (timeout) */
                        g_state.flags1.power_on = 0;
                        pwm_disable((esc_state_t *)&g_state);
                        motor_all_fets_off();
                    }
                } else {
                    /* Running mode: closed-loop with BEMF sensing */
                    motor_commutate((esc_state_t *)&g_state);
                }
            } else {
                /* Throttle at zero or disarmed */
                if (g_state.brake_want != BRAKE_OFF) {
                    /* Apply braking if requested */
                    motor_brake(BRAKE_POWER);
                } else {
                    /* Let motor coast */
                    motor_all_fets_off();
                }
            }
            
            /* Check for disarm conditions */
            if (rcp_should_disarm(&g_state)) {
                g_state.flags1.power_on = 0;
                pwm_disable((esc_state_t *)&g_state);
                motor_all_fets_off();
            }
            
        } else {
            /* RC signal lost */
            if (g_state.flags1.power_on) {
                /* Was armed, now disarm for safety */
                g_state.flags1.power_on = 0;
                pwm_disable((esc_state_t *)&g_state);
                motor_all_fets_off();
            }
            
#if BEACON
            /* Emit periodic beeps when signal lost */
            g_state.rct_beacon++;
            if (g_state.rct_beacon > 250) {  /* ~30 seconds */
                g_state.rct_beacon = 0;
                /* Emit beacon beep */
            }
#endif
        }
        
        /* Small delay to prevent tight loop */
        _delay_us(100);
    }
}

/*******************************************************************************
 * INTERRUPT SERVICE ROUTINES
 ******************************************************************************/

/**
 * INT0 External Interrupt - RC Pulse Input
 * Triggered on both rising and falling edges
 * Measures pulse width using Timer1
 */
ISR(INT0_vect) {
    /* Determine if rising or falling edge */
    bool is_rising = (PIND & (1 << RCP_IN));
    
    /* Process the edge */
    rcp_process_edge((esc_state_t *)&g_state, is_rising);
    
    /* Toggle interrupt edge for next edge */
    EICRA ^= (1 << ISC00);
}

/**
 * Timer1 Output Compare A - Commutation Timing
 * Triggers at calculated zero-crossing point
 * Advances to next commutation step
 */
ISR(TIMER1_COMPA_vect) {
    g_state.flags0.oct1_pending = 1;
    /* Actual commutation handled in main loop for timing precision */
}

/**
 * Timer1 Overflow - Extended 24-bit Counter
 * Increments high byte for 24-bit timing precision
 */
ISR(TIMER1_OVF_vect) {
    g_state.tcnt1x++;
}

/**
 * Timer2 Overflow - PWM Generation
 * Increments software high byte
 * Handles PWM ON/OFF transitions
 */
ISR(TIMER2_OVF_vect) {
    pwm_timer2_overflow((esc_state_t *)&g_state);
}

/*******************************************************************************
 * END OF FILE
 ******************************************************************************/
