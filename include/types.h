/**
 * @file types.h
 * @brief Type definitions and data structures for SimonK ESC firmware
 * 
 * This file defines all custom types, enumerations, bit flags, and
 * data structures used throughout the firmware.
 * 
 * @author C Port 2025
 */

#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * FIXED-POINT ARITHMETIC TYPES
 * The firmware uses 16.16 fixed-point math for precise RC pulse scaling
 ******************************************************************************/

/** 16.16 fixed-point number (16 bits integer, 16 bits fractional) */
typedef struct {
    uint16_t frac;  /**< Fractional part (lower 16 bits) */
    uint16_t whole; /**< Integer part (upper 16 bits) */
} fixed_16_16_t;

/** 24-bit unsigned integer (used for timing measurements) */
typedef struct {
    uint16_t low;   /**< Lower 16 bits */
    uint8_t high;   /**< Upper 8 bits */
} uint24_t;

/*******************************************************************************
 * STATE FLAGS
 * These bit flags track the ESC's operational state
 ******************************************************************************/

/**
 * State flags register 0 (flags0)
 * General system state and mode flags
 */
typedef struct {
    uint8_t oct1_pending    : 1;  /**< Output Compare Timer1 interrupt pending */
    uint8_t set_duty        : 1;  /**< Update duty cycle during evaluate_rc */
    uint8_t rcp_error       : 1;  /**< Corrupted PWM input detected */
    uint8_t rcp_alias       : 1;  /**< RC alias (oneshot125) mode active */
    uint8_t eeprom_reset    : 1;  /**< Reset EEPROM to defaults */
    uint8_t eeprom_write    : 1;  /**< Save settings to EEPROM */
    uint8_t uart_sync       : 1;  /**< Waiting for UART throttle byte */
    uint8_t no_calibration  : 1;  /**< Disallow calibration (unsafe reset) */
} state_flags_0_t;

/**
 * State flags register 1 (flags1)
 * Motor control and communication mode flags
 */
typedef struct {
    uint8_t power_on        : 1;  /**< FET switching enabled (armed) */
    uint8_t full_power      : 1;  /**< 100% duty - don't switch off */
    uint8_t i2c_mode        : 1;  /**< Receiving updates via I2C */
    uint8_t uart_mode       : 1;  /**< Receiving updates via UART */
    uint8_t eval_rc         : 1;  /**< Evaluate RC during OCT1 wait */
    uint8_t aco_edge_high   : 1;  /**< Looking for comparator high edge */
    uint8_t startup         : 1;  /**< Startup phase active */
    uint8_t reverse         : 1;  /**< Reverse commutation direction */
} state_flags_1_t;

/**
 * State flags register 2 (flags2)
 * FET state and timing flags
 */
typedef struct {
    uint8_t a_fet           : 1;  /**< Phase A FET being PWMed */
    uint8_t b_fet           : 1;  /**< Phase B FET being PWMed */
    uint8_t c_fet           : 1;  /**< Phase C FET being PWMed */
    uint8_t reserved        : 3;  /**< Reserved for future use */
    uint8_t timing_fast     : 1;  /**< Timing fits in 16 bits */
    uint8_t skip_cpwm       : 1;  /**< Skip complementary PWM (short off) */
} state_flags_2_t;

/** Bitmask for all FET flags */
#define ALL_FETS_MASK   0x07

/*******************************************************************************
 * MOTOR COMMUTATION STATES
 * Six-step commutation sequence for BLDC motor control
 ******************************************************************************/

/**
 * Commutation step enumeration
 * Defines the 6 electrical steps in one electrical revolution
 */
typedef enum {
    COM_STEP_1 = 0,  /**< A+ B- (sense C) */
    COM_STEP_2 = 1,  /**< A+ C- (sense B) */
    COM_STEP_3 = 2,  /**< B+ C- (sense A) */
    COM_STEP_4 = 3,  /**< B+ A- (sense C) */
    COM_STEP_5 = 4,  /**< C+ A- (sense B) */
    COM_STEP_6 = 5,  /**< C+ B- (sense A) */
} commutation_step_t;

/** Number of commutation steps per electrical revolution */
#define COMMUTATION_STEPS   6

/*******************************************************************************
 * BRAKE MODES
 ******************************************************************************/

/**
 * Brake type enumeration
 * Different braking modes available
 */
typedef enum {
    BRAKE_OFF = 0,      /**< No braking, motor freewheels */
    BRAKE_STANDARD = 1, /**< Normal drag brake at neutral */
    BRAKE_LOW = 2,      /**< Low pulse brake (RC car style) */
} brake_type_t;

/*******************************************************************************
 * RC INPUT MODES
 ******************************************************************************/

/**
 * RC input processing mode
 */
typedef enum {
    RC_MODE_STANDARD = 0,  /**< Standard mode (low=stop, high=full) */
    RC_MODE_REVERSED = 1,  /**< RC car mode (low=reverse, high=forward) */
    RC_MODE_ONESHOT = 2,   /**< Oneshot125 mode (125-250µs pulses) */
} rc_mode_t;

/*******************************************************************************
 * EEPROM DATA STRUCTURE
 * Configuration saved to EEPROM for persistence across power cycles
 ******************************************************************************/

/**
 * EEPROM stored configuration
 * This structure is saved to/loaded from EEPROM
 * Order matches assembly version for compatibility
 */
typedef struct {
    /** EEPROM signature (validates stored data) */
    uint16_t signature;
    
    /** High throttle pulse calibration (in CPU clock cycles) */
    uint16_t puls_high;
    
    /** Low throttle pulse calibration (in CPU clock cycles) */
    uint16_t puls_low;
    
    /** Neutral throttle pulse calibration (RC car mode only) */
    uint16_t puls_neutral;
    
#if USE_I2C
    /** BLConfig revision number */
    uint8_t blc_revision;
    
    /** BLConfig settings mask */
    uint8_t blc_setmask;
    
    /** BLConfig PWM scaling */
    uint8_t blc_pwmscaling;
    
    /** BLConfig current limit */
    uint8_t blc_currlimit;
    
    /** BLConfig temperature limit */
    uint8_t blc_templimit;
    
    /** BLConfig current scaling */
    uint8_t blc_currscale;
    
    /** BLConfig bit configuration (bit 0 = MOTOR_REVERSE) */
    uint8_t blc_bitconfig;
    
    /** BLConfig checksum (0xAA + sum of above bytes) */
    uint8_t blc_checksum;
#endif
} eeprom_config_t;

/*******************************************************************************
 * RUNTIME STATE STRUCTURE
 * All volatile runtime variables grouped for clarity
 ******************************************************************************/

/**
 * Main runtime state structure
 * Contains all variables that change during normal operation
 */
typedef struct {
    /** Original OSCCAL calibration value (saved on startup) */
    uint8_t orig_osccal;
    
    /** Number of successful startup rounds (reliability counter) */
    uint8_t goodies;
    
    /** Power step skip counter (for gradual power changes) */
    uint8_t powerskip;
    
    /** Extended byte of OCR1A for 24-bit compare */
    uint8_t ocr1ax;
    
    /** Extended byte of TCNT1 for 24-bit timing */
    uint8_t tcnt1x;
    
    /** Next PWM ON interrupt vector pointer */
    uint8_t pwm_on_ptr;
    
    /** Boot loader jump counter (increments while RC timeout = 0) */
    uint8_t rct_boot;
    
    /** Beacon counter (increments while RC timeout = 0 for disarm/beep) */
    uint8_t rct_beacon;
    
    /** Idle beacon counter (beeps when armed but idle) */
    uint8_t idle_beacon;
    
    /** RC pulse error beep counter */
    uint8_t rcp_beep_count;
    
    /** RC signal timeout counter */
    uint8_t rc_timeout;
    
    /** Current duty cycle (16-bit, one's complement for low byte) */
    uint16_t duty;
    
    /** Off duty cycle (16-bit) */
    uint16_t off_duty;
    
    /** Received throttle value (16-bit) */
    uint16_t rx_throttle;
    
    /** System control duty limit (16-bit) */
    uint16_t sys_control;
    
    /** Timing-based duty limit (16-bit) */
    uint16_t timing_duty;
    
    /** Desired RC duty cycle (16-bit) */
    uint16_t rc_duty;
    
    /** Last TCNT1 reading (24-bit for timing precision) */
    uint24_t last_tcnt1;
    
    /** Second-to-last TCNT1 reading (for acceleration calculation) */
    uint24_t l2_tcnt1;
    
    /** Timing interval of 2 commutations (24-bit) */
    uint24_t timing;
    
    /** Time of last commutation (24-bit) */
    uint24_t com_time;
    
    /** Startup delay counter */
    uint8_t start_delay;
    
    /** Startup power modulation counter */
    uint8_t start_modulate;
    
    /** Startup failure counter */
    uint8_t start_fail;
    
    /** Forward scaling multiplier (16.16 fixed-point) */
    fixed_16_16_t fwd_scale;
    
    /** Reverse scaling multiplier (16.16 fixed-point) */
    fixed_16_16_t rev_scale;
    
    /** Neutral throttle offset (16-bit, in CPU_MHZ units) */
    uint16_t neutral;
    
#if RCP_DEADBAND && defined(RCP_ALIAS_SHIFT)
    /** Deadband scaled for possible input alias */
    uint16_t deadband;
#endif

#if LOW_BRAKE
    /** Low brake position with deadband applied */
    uint16_t low_brake_pos;
#endif

#if USE_I2C
    /** I2C maximum PWM value */
    uint8_t i2c_max_pwm;
    
    /** I2C receive state machine state */
    uint8_t i2c_rx_state;
    
    /** I2C BLConfig offset */
    uint8_t i2c_blc_offset;
#endif

    /** Motor number for serial control */
    uint8_t motor_count;
    
    /** Brake speed subtrahend (power of two) */
    uint8_t brake_sub;
    
    /** Type of brake desired */
    brake_type_t brake_want;
    
    /** Type of brake currently active */
    brake_type_t brake_active;
    
    /** Current commutation step (0-5) */
    commutation_step_t com_step;
    
    /** Timer2 high byte (software extended) */
    uint8_t tcnt2h;
    
    /** State flags register 0 */
    state_flags_0_t flags0;
    
    /** State flags register 1 */
    state_flags_1_t flags1;
    
    /** State flags register 2 */
    state_flags_2_t flags2;
    
} esc_state_t;

/*******************************************************************************
 * INTERRUPT CONTEXT STRUCTURE
 * Temporary variables used only within interrupts
 ******************************************************************************/

/**
 * Interrupt temporary storage
 * These are register-backed in the assembly version (r20, r21, r9)
 */
typedef struct {
    uint8_t temp1;  /**< General temporary (i_temp1 in assembly) */
    uint8_t temp2;  /**< General temporary (i_temp2 in assembly) */
    uint8_t sreg;   /**< Saved SREG (i_sreg in assembly) */
} interrupt_temps_t;

#endif /* TYPES_H */
