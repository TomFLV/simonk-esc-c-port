/**
 * @file config.h
 * @brief SimonK ESC Firmware Configuration - C Port for ATmega328P
 * 
 * This file contains all user-configurable parameters and feature flags
 * for the SimonK ESC firmware. Ported from the original AVR assembly
 * implementation to C for improved readability and maintainability.
 * 
 * Original Author: Bernhard Konze (tp-18a, 2004)
 * Extended by: Simon Kirby and contributors (2011-2012)
 * C Port: 2025
 * 
 * @note This firmware is provided AS-IS with NO WARRANTY. Use at your own
 *       risk and always test without propellers!
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <avr/io.h>

/*******************************************************************************
 * HARDWARE CONFIGURATION
 ******************************************************************************/

/** CPU clock frequency in Hz (10MHz external crystal on Schulze 40.160) */
#define F_CPU           10000000UL

/** CPU clock frequency in MHz (derived from F_CPU) */
#define CPU_MHZ         (F_CPU / 1000000UL)

/** Board type identifier */
#define BOARD_SCHULZE_40_160    1

/*******************************************************************************
 * INPUT/OUTPUT CONFIGURATION
 ******************************************************************************/

/** Use INT0 for RC pulse input (1=enabled, 0=disabled) */
#define USE_INT0        1

/** Use Input Capture for RC pulse input (1=enabled, 0=disabled) */
#define USE_ICP         0

/** Enable I2C communication (MultiWii-style) */
#define USE_I2C         0

/** Enable UART communication for debugging/control */
#define USE_UART        0

/*******************************************************************************
 * MOTOR TIMING AND CONTROL
 ******************************************************************************/

/** 
 * Motor timing advance in degrees (0-30)
 * - 0 degrees: Maximum delay, smoothest but less efficient
 * - 15 degrees: Balanced
 * - 18 degrees: Default for most motors
 * - 30 degrees: No delay, maximum efficiency but may cause issues
 */
#define MOTOR_ADVANCE   18

/** 
 * Additional timing offset in microseconds
 * Allows fine-tuning of motor timing beyond MOTOR_ADVANCE
 */
#define TIMING_OFFSET   0

/** 
 * Enable motor brake during neutral/idle (motor drag brake)
 * 0 = Disabled, motor freewheels
 * 1 = Enabled, provides braking force at idle
 */
#define MOTOR_BRAKE     0

/** 
 * Enable brake on very short RC pulse (thumb brake for RC cars)
 * Similar to Airtronics XL2P radio brake feature
 */
#define LOW_BRAKE       0

/** 
 * Reverse normal commutation direction
 * 0 = Normal rotation
 * 1 = Reversed rotation
 */
#define MOTOR_REVERSE   0

/*******************************************************************************
 * PWM CONFIGURATION
 ******************************************************************************/

/**
 * Complementary PWM mode
 * During PWM off-time, switch high-side on instead of letting it float
 * WARNING: Unsafe on some board designs! Can cause shoot-through.
 * 0 = Disabled (safe default)
 * 1 = Enabled (only if board supports it)
 */
#define COMP_PWM        0

/**
 * Dead time for low-side FET switching (nanoseconds)
 * Only used when COMP_PWM is enabled
 * Prevents shoot-through by ensuring both FETs are never on simultaneously
 * Range: 0-2437ns at 16MHz, steps of 62.5ns
 */
#define DEAD_LOW_NS     300

/**
 * Dead time for high-side FET switching (nanoseconds)
 * Only used when COMP_PWM is enabled
 * Maximum is roughly one PWM period
 */
#define DEAD_HIGH_NS    300

/** Dead time in CPU clock cycles (low-side) */
#define DEAD_TIME_LOW   ((DEAD_LOW_NS * CPU_MHZ) / 1000)

/** Dead time in CPU clock cycles (high-side) */
#define DEAD_TIME_HIGH  ((DEAD_HIGH_NS * CPU_MHZ) / 1000)

/**
 * Minimum PWM duty cycle
 * Too low and FETs won't turn on properly, causing hard starting
 * Value is in timer ticks
 */
#ifndef MIN_DUTY
#define MIN_DUTY        (56 * CPU_MHZ / 16)
#endif

/**
 * Number of PWM power steps
 * Too high causes PWM frequency to drop into audible range
 * Too low reduces motor control resolution
 * Formula gives ~18kHz PWM at 16MHz, ~11kHz at 10MHz
 */
#ifndef POWER_RANGE
#define POWER_RANGE     (800 * CPU_MHZ / 16 + MIN_DUTY)
#endif

/** Maximum power level (top of PWM range) */
#define MAX_POWER       (POWER_RANGE - 1)

/** Power limit during cool starting phase to reduce heating */
#define PWR_COOL_START  (POWER_RANGE / 24)

/** Minimum power to actually start the motor */
#define PWR_MIN_START   (POWER_RANGE / 6)

/** Maximum power during startup if motor still not running */
#define PWR_MAX_START   (POWER_RANGE / 4)

/** Power limit when running slower than TIMING_RANGE1 */
#define PWR_MAX_RPM1    (POWER_RANGE / 4)

/** Power limit when running slower than TIMING_RANGE2 */
#define PWR_MAX_RPM2    (POWER_RANGE / 2)

/*******************************************************************************
 * RC PULSE CONFIGURATION
 ******************************************************************************/

/**
 * Enable RC car-style forward/reverse throttle control
 * 0 = Standard airplane/copter mode (low=stop, high=full)
 * 1 = RC car mode (low=reverse, center=neutral, high=forward)
 */
#define RC_PULS_REVERSE 0

/**
 * Enable run-time calibration of min/max pulse lengths
 * Allows ESC to learn transmitter endpoints on first power-up
 * 1 = Enabled (recommended for boards without external oscillator)
 * 0 = Use hardcoded values only
 */
#define RC_CALIBRATION  1

/**
 * Limit maximum throttle jump per update cycle
 * Helps prevent overcurrent when throttle is increased too quickly
 * 0 = Disabled (instant response)
 * 1 = Enabled (gradual power increase)
 */
#define SLOW_THROTTLE   0

/** Default stop pulse width in microseconds (motor stopped at or below) */
#define STOP_RC_PULS    1060

/** Default full throttle pulse width in microseconds */
#define FULL_RC_PULS    1860

/** Maximum accepted pulse width (longer pulses are discarded) */
#define MAX_RC_PULS     2400

/** Minimum accepted pulse width (shorter pulses are discarded) */
#define MIN_RC_PULS     768

/** Calculated mid-point pulse width */
#define MID_RC_PULS     ((STOP_RC_PULS + FULL_RC_PULS) / 2)

/**
 * Enable 1/8th PWM input alias ("oneshot125" mode)
 * Allows 125-250µs pulses to be interpreted as 1000-2000µs
 * 0-7: Bit shift amount for alias mode
 */
#define RCP_ALIAS_SHIFT 3

/** Beep at stop if invalid PWM pulses were received */
#define BEEP_RCP_ERROR  0

/** Number of 65536µs periods before considering RC pulse lost */
#define RCP_TOT         2

/** Maximum pulse drift/jitter allowed during programming (microseconds) */
#define MAX_DRIFT_PULS  10

#if RC_PULS_REVERSE
    /** Deadband for RC car mode (don't start until this far from neutral) */
    #define RCP_DEADBAND    50
    /** Programming mode entry pulse width (normally 1660µs) */
    #define PROGRAM_RC_PULS ((STOP_RC_PULS + FULL_RC_PULS * 3) / 4)
#else
    /** No deadband in standard mode */
    #define RCP_DEADBAND    0
    /** Programming mode entry pulse width (normally 1460µs) */
    #define PROGRAM_RC_PULS ((STOP_RC_PULS + FULL_RC_PULS) / 2)
#endif

#if LOW_BRAKE
    /** Brake deadband in microseconds below low pulse */
    #define RCP_LOW_DBAND   60
#endif

/*******************************************************************************
 * BRAKING CONFIGURATION
 ******************************************************************************/

/** 
 * Brake force (exponential, so start fairly high)
 * Value is fraction of MAX_POWER
 */
#define BRAKE_POWER     (MAX_POWER * 2 / 3)

/** 
 * Brake acceleration speed
 * 0 = Slowest, 8 = Fastest
 */
#define BRAKE_SPEED     3

/** Low brake power level */
#define LOW_BRAKE_POWER (MAX_POWER * 2 / 3)

/** Low brake speed */
#define LOW_BRAKE_SPEED 5

/*******************************************************************************
 * TIMING THRESHOLDS
 ******************************************************************************/

/** Minimum timing (slowest speed): 8192µs per commutation */
#define TIMING_MIN      0x8000

/** Timing range 1: 4096µs per commutation */
#define TIMING_RANGE1   0x4000

/** Timing range 2: 2048µs per commutation */
#define TIMING_RANGE2   0x2000

/** Timing range 3: 1024µs per commutation */
#define TIMING_RANGE3   0x1000

/** Maximum timing (fastest speed): 32µs per commutation (312,500 eRPM) */
#define TIMING_MAX      0x0080

/*******************************************************************************
 * STARTUP CONFIGURATION
 ******************************************************************************/

/** Timeout per commutation for zero-crossing detection during startup */
#define TIMEOUT_START   48000

/**
 * Initial post-commutation wait during startup (microseconds)
 * Gives rotor time to settle before checking back-EMF
 */
#ifndef START_DELAY_US
#define START_DELAY_US  0
#endif

/** Microseconds per start delay step */
#define START_DSTEP_US  8

/** Wait step count increase (wraps in a byte) */
#define START_DELAY_INC 15

/** Power modulation step count increase during startup */
#define START_MOD_INC   4

/** Power modulation limit (reduce power when reached to avoid overheating) */
#define START_MOD_LIMIT 48

/** Startup failure counter increment (wraps = disarm) */
#define START_FAIL_INC  16

/** Number of good startup cycles needed to transition to running mode */
#define ENOUGH_GOODIES  12

/*******************************************************************************
 * ZERO-CROSSING DETECTION
 ******************************************************************************/

/** Number of ZC check loops under which PWM noise doesn't matter */
#define ZC_CHECK_FAST   12

/** Maximum ZC checking time (about 1/2 PWM interval) */
#define ZC_CHECK_MAX    (POWER_RANGE / 32)

/** Minimum ZC checking time */
#define ZC_CHECK_MIN    3

/*******************************************************************************
 * BATTERY PROTECTION (Low Voltage Cutoff)
 ******************************************************************************/

/** Maximum battery cell voltage in decivolts (4.3V per cell) */
#define CELL_MAX_DV     43

/** Minimum battery cell voltage in decivolts (3.5V per cell) */
#define CELL_MIN_DV     35

/**
 * Number of battery cells
 * 0 = Auto-detect
 * >0 = Hard-coded count (for reliable LVC above ~4S)
 */
#define CELL_COUNT      0

/** Blip out cell count before arming (audible confirmation) */
#define BLIP_CELL_COUNT 0

/*******************************************************************************
 * BEACONING AND ALERTS
 ******************************************************************************/

/** Beep periodically when RC signal is lost */
#define BEACON          1

/** Beep periodically if idle for a long period */
#define BEACON_IDLE     0

/*******************************************************************************
 * HARDWARE VALIDATION
 ******************************************************************************/

/**
 * Check for correct pin configuration, sense inputs, and functioning MOSFETs
 * Performs self-test on startup
 * 0 = Disabled
 * 1 = Enabled (recommended)
 */
#ifndef CHECK_HARDWARE
#define CHECK_HARDWARE  0
#endif

/*******************************************************************************
 * DEBUGGING
 ******************************************************************************/

/** Output endless loop of all ADC values (disables normal operation) */
#define DEBUG_ADC_DUMP  0

/** Output sync pulses on MOSI/SCK, debug flag on MISO */
#define MOTOR_DEBUG     0

/*******************************************************************************
 * I2C CONFIGURATION (MultiWii-style)
 ******************************************************************************/

/** I2C slave address for MultiWii compatibility */
#define I2C_ADDR        0x50

/** Motor ID for I2C or UART motor number */
#define MOTOR_ID        1

/*******************************************************************************
 * TIMER PRESCALER CONFIGURATION
 ******************************************************************************/

/** Timer0 prescaler: clk/8 = 2MHz @ 16MHz CPU, 1.25MHz @ 10MHz CPU */
#define T0CLK           (1 << CS01)

/** Timer1 prescaler: clk/1 = full CPU frequency */
#define T1CLK           ((1 << CS10) | (USE_ICP << ICES1) | (USE_ICP << ICNC1))

/** Timer2 prescaler: clk/1 = full CPU frequency */
#define T2CLK           (1 << CS20)

/*******************************************************************************
 * EEPROM CONFIGURATION
 ******************************************************************************/

/** EEPROM signature value (random 16-bit identifier) */
#define EEPROM_SIGN     31337

/** Offset into 512-byte EEPROM space */
#define EEPROM_OFFSET   0x80

/*******************************************************************************
 * BOOTLOADER CONFIGURATION
 ******************************************************************************/

/** Enable boot loader support (0=disabled for ISP programming) */
#define BOOT_LOADER     0

/** Enable jump to boot loader */
#define BOOT_JUMP       0

/** Boot loader start address (for ATmega328P) */
#define BOOT_START      0x7800  // THIRDBOOTSTART

#endif /* CONFIG_H */
