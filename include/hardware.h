/**
 * @file hardware.h
 * @brief Hardware pin definitions for Schulze 40.160 ESC with ATmega328P
 * 
 * This file defines all hardware-specific pin mappings, port configurations,
 * and hardware-dependent macros for the Schulze 40.160 ESC board.
 * 
 * Hardware specifications:
 * - MCU: ATmega328P @ 10MHz external crystal
 * - Gate Drivers: 3x IR2104 (all-NFET bootstrap configuration)
 * - Input: Opto-isolated throttle via TLP281 on INT0
 * - BEMF Sensing: ADC inputs with RC filtering
 * 
 * @author C Port 2025
 */

#ifndef HARDWARE_H
#define HARDWARE_H

#include <avr/io.h>
#include "config.h"

/*******************************************************************************
 * PORT B - FET DRIVER OUTPUTS
 * All 6 FETs are controlled via Port B
 ******************************************************************************/

/** Phase A High-Side FET (bootstrap driver) */
#define ApFET           PB0
#define ApFET_PORT      PORTB
#define ApFET_DDR       DDRB
#define ApFET_PIN       PINB

/** Phase A Low-Side FET */
#define AnFET           PB1
#define AnFET_PORT      PORTB
#define AnFET_DDR       DDRB
#define AnFET_PIN       PINB

/** Phase B High-Side FET (bootstrap driver) */
#define BpFET           PB2
#define BpFET_PORT      PORTB
#define BpFET_DDR       DDRB
#define BpFET_PIN       PINB

/** Phase B Low-Side FET */
#define BnFET           PB3
#define BnFET_PORT      PORTB
#define BnFET_DDR       DDRB
#define BnFET_PIN       PINB

/** Phase C High-Side FET (bootstrap driver) */
#define CpFET           PB4
#define CpFET_PORT      PORTB
#define CpFET_DDR       DDRB
#define CpFET_PIN       PINB

/** Phase C Low-Side FET */
#define CnFET           PB5
#define CnFET_PORT      PORTB
#define CnFET_DDR       DDRB
#define CnFET_PIN       PINB

/** Port B initialization value (all FETs off) */
#define INIT_PB         0

/** Port B direction (all FETs as outputs) */
#define DIR_PB          ((1 << ApFET) | (1 << AnFET) | (1 << BpFET) | \
                         (1 << BnFET) | (1 << CpFET) | (1 << CnFET))

/*******************************************************************************
 * PORT C - ADC INPUTS
 * Used for battery voltage sensing and BEMF detection
 ******************************************************************************/

/** Battery voltage divider input (ADC0) */
#define ADC_VOLTAGE     0
#define MUX_VOLTAGE     ADC_VOLTAGE

/** Phase A BEMF sense input (ADC3) */
#define ADC_BEMF_A      3
#define MUX_A           ADC_BEMF_A

/** Phase B BEMF sense input (ADC4) */
#define ADC_BEMF_B      4
#define MUX_B           ADC_BEMF_B

/** Phase C BEMF sense input (ADC5) */
#define ADC_BEMF_C      5
#define MUX_C           ADC_BEMF_C

/** Port C initialization value (no pull-ups) */
#define INIT_PC         0

/** Port C direction (all inputs) */
#define DIR_PC          0

/** Voltage divider ratio calculation (for battery monitoring) */
#define O_POWER         220  // High side resistor in kOhms
#define O_GROUND        51   // Low side resistor in kOhms

/*******************************************************************************
 * PORT D - MISCELLANEOUS I/O
 ******************************************************************************/

/** RC throttle input on INT0 (opto-isolated via TLP281) */
#define RCP_IN          PD2
#define RCP_PORT        PORTD
#define RCP_DDR         DDRD
#define RCP_PIN         PIND

/** Port D initialization value */
#define INIT_PD         0

/** Port D direction (all inputs except UART TX if enabled) */
#define DIR_PD          0

/*******************************************************************************
 * FET CONTROL MACROS
 * These macros provide safe, readable FET switching operations
 ******************************************************************************/

/**
 * Turn on Phase A high-side FET
 * @note Ensure low-side is off before calling to prevent shoot-through
 */
#define ApFET_on        ApFET_PORT |= (1 << ApFET)

/**
 * Turn off Phase A high-side FET
 */
#define ApFET_off       ApFET_PORT &= ~(1 << ApFET)

/**
 * Turn on Phase A low-side FET
 * @note Ensure high-side is off before calling to prevent shoot-through
 */
#define AnFET_on        AnFET_PORT |= (1 << AnFET)

/**
 * Turn off Phase A low-side FET
 */
#define AnFET_off       AnFET_PORT &= ~(1 << AnFET)

/**
 * Turn on Phase B high-side FET
 */
#define BpFET_on        BpFET_PORT |= (1 << BpFET)

/**
 * Turn off Phase B high-side FET
 */
#define BpFET_off       BpFET_PORT &= ~(1 << BpFET)

/**
 * Turn on Phase B low-side FET
 */
#define BnFET_on        BnFET_PORT |= (1 << BnFET)

/**
 * Turn off Phase B low-side FET
 */
#define BnFET_off       BnFET_PORT &= ~(1 << BnFET)

/**
 * Turn on Phase C high-side FET
 */
#define CpFET_on        CpFET_PORT |= (1 << CpFET)

/**
 * Turn off Phase C high-side FET
 */
#define CpFET_off       CpFET_PORT &= ~(1 << CpFET)

/**
 * Turn on Phase C low-side FET
 */
#define CnFET_on        CnFET_PORT |= (1 << CnFET)

/**
 * Turn off Phase C low-side FET
 */
#define CnFET_off       CnFET_PORT &= ~(1 << CnFET)

/**
 * Turn off ALL FETs (emergency shutdown)
 * Used for safety, overcurrent protection, and during commutation
 */
#define ALL_FETS_OFF    PORTB &= ~DIR_PB

/*******************************************************************************
 * COMPARATOR CONFIGURATION
 * ATmega328P analog comparator setup for BEMF zero-crossing detection
 ******************************************************************************/

/**
 * Analog Comparator Multiplexer Enable bit
 * When set, allows ADC multiplexer to be used with comparator
 */
#define ACME            6  // Bit 6 in ADCSRB (SFIOR equivalent)

/*******************************************************************************
 * HARDWARE INITIALIZATION MACRO
 * Sets up all ports to their initial states
 ******************************************************************************/

/**
 * Initialize all I/O ports
 * - Port B: FET drivers as outputs, all off
 * - Port C: ADC inputs
 * - Port D: RC input and UART (if enabled)
 */
static inline void init_ports(void) {
    // Port B - FET driver outputs
    DDRB = DIR_PB;          // Set FET pins as outputs
    PORTB = INIT_PB;        // All FETs off initially
    
    // Port C - ADC inputs
    DDRC = DIR_PC;          // All inputs for ADC
    PORTC = INIT_PC;        // No pull-ups needed
    
    // Port D - RC input and misc
    DDRD = DIR_PD;          // RC input, UART TX if enabled
    PORTD = INIT_PD;        // No pull-up (opto-isolated input)
}

/*******************************************************************************
 * TIMING AND PWM CONFIGURATION
 ******************************************************************************/

/**
 * High-side PWM mode
 * 1 = PWM the high-side FETs (typical for all-NFET with bootstrap)
 * 0 = PWM the low-side FETs
 */
#define HIGH_SIDE_PWM   1

/**
 * BEMF ADC mode
 * This board uses ADC for BEMF sensing rather than analog comparator
 */
#define BEMF_ADC_MODE   1

/*******************************************************************************
 * COMMUTATION STATE DEFINITIONS
 * Defines which FETs are active for each of the 6 commutation steps
 ******************************************************************************/

/**
 * Commutation sequence for 6-step BLDC control
 * Each step defines which high-side and low-side FETs to energize
 * 
 * Step 1: A-high, B-low  (C floating for BEMF sensing)
 * Step 2: A-high, C-low  (B floating for BEMF sensing)
 * Step 3: B-high, C-low  (A floating for BEMF sensing)
 * Step 4: B-high, A-low  (C floating for BEMF sensing)
 * Step 5: C-high, A-low  (B floating for BEMF sensing)
 * Step 6: C-high, B-low  (A floating for BEMF sensing)
 * 
 * Then repeat...
 */

#endif /* HARDWARE_H */
