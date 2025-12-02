/**
 * @file eeprom.h
 * @brief EEPROM management and throttle calibration
 * 
 * This module handles:
 * - Reading/writing configuration to EEPROM
 * - Throttle calibration (learning min/max/neutral pulse widths)
 * - EEPROM signature validation
 * - Default value initialization
 * 
 * @author C Port 2025
 */

#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>
#include <stdbool.h>
#include "types.h"

/*******************************************************************************
 * EEPROM MEMORY MAP
 * Structure is laid out at EEPROM_OFFSET for compatibility
 ******************************************************************************/

/** Base address in EEPROM where configuration is stored */
#define EEPROM_BASE_ADDR    EEPROM_OFFSET

/*******************************************************************************
 * PUBLIC FUNCTION PROTOTYPES
 ******************************************************************************/

/**
 * Initialize EEPROM subsystem
 * - Checks if valid configuration exists in EEPROM
 * - Loads configuration if signature is valid
 * - Writes default configuration if signature is invalid or reset requested
 * 
 * @return true if valid config was loaded, false if defaults were used
 */
bool eeprom_init(void);

/**
 * Read configuration block from EEPROM
 * Reads the entire eeprom_config_t structure from EEPROM into RAM
 * 
 * @param config Pointer to config structure to fill
 */
void eeprom_read_config(eeprom_config_t *config);

/**
 * Write configuration block to EEPROM
 * Writes the entire eeprom_config_t structure from RAM to EEPROM
 * 
 * @param config Pointer to config structure to save
 */
void eeprom_write_config(const eeprom_config_t *config);

/**
 * Write default configuration to EEPROM
 * Used on first boot or when reset is requested
 */
void eeprom_write_defaults(void);

/**
 * Check if EEPROM contains valid configuration
 * Validates signature at EEPROM location
 * 
 * @return true if signature matches, false otherwise
 */
bool eeprom_is_valid(void);

/**
 * Read a single byte from EEPROM
 * Low-level EEPROM read with busy-wait
 * 
 * @param address EEPROM address to read (0-1023 for ATmega328P)
 * @return Byte value at specified address
 */
uint8_t eeprom_read_byte(uint16_t address);

/**
 * Write a single byte to EEPROM
 * Low-level EEPROM write with busy-wait
 * Automatically waits for previous write to complete
 * 
 * @param address EEPROM address to write (0-1023 for ATmega328P)
 * @param data Byte value to write
 */
void eeprom_write_byte(uint16_t address, uint8_t data);

/**
 * Read a 16-bit word from EEPROM
 * Reads two bytes in little-endian order
 * 
 * @param address EEPROM address (must be word-aligned for efficiency)
 * @return 16-bit value
 */
uint16_t eeprom_read_word(uint16_t address);

/**
 * Write a 16-bit word to EEPROM
 * Writes two bytes in little-endian order
 * 
 * @param address EEPROM address
 * @param data 16-bit value to write
 */
void eeprom_write_word(uint16_t address, uint16_t data);

/*******************************************************************************
 * THROTTLE CALIBRATION FUNCTIONS
 ******************************************************************************/

/**
 * Check if throttle calibration mode should be entered
 * Called during initialization to detect calibration request
 * Calibration is triggered by powering on with throttle above PROGRAM_RC_PULS
 * 
 * @param current_pulse Current RC pulse width in microseconds
 * @return true if calibration should start, false for normal operation
 */
bool eeprom_check_calibration_request(uint16_t current_pulse);

/**
 * Run throttle calibration procedure
 * Interactive calibration sequence:
 * 1. Detect high endpoint (1 beep)
 * 2. Detect low endpoint (2 beeps)
 * 3. Detect neutral (3 beeps, only if RC_PULS_REVERSE enabled)
 * 4. Auto-save to EEPROM after brief stability period
 * 
 * This function blocks until calibration is complete or times out
 * 
 * @return true if calibration succeeded and was saved
 */
bool eeprom_run_calibration(void);

/**
 * Calculate RC pulse scaling factors from calibration
 * Computes 16.16 fixed-point multipliers to scale RC input to POWER_RANGE
 * Applies safety margins (1/16 on low end, 1/32 on high end)
 * 
 * @param config Pointer to configuration with calibrated pulse widths
 * @param fwd_scale Output: forward direction scale factor
 * @param rev_scale Output: reverse direction scale factor (if RC_PULS_REVERSE)
 * @param neutral Output: neutral offset value
 */
void eeprom_calculate_scaling(const eeprom_config_t *config,
                               fixed_16_16_t *fwd_scale,
                               fixed_16_16_t *rev_scale,
                               uint16_t *neutral);

#if USE_I2C
/**
 * Validate I2C configuration checksum
 * BLConfig uses simple checksum: 0xAA + sum of config bytes
 * 
 * @param config Pointer to configuration
 * @return true if checksum is valid
 */
bool eeprom_validate_i2c_checksum(const eeprom_config_t *config);

/**
 * Calculate I2C configuration checksum
 * 
 * @param config Pointer to configuration
 * @return Calculated checksum value
 */
uint8_t eeprom_calculate_i2c_checksum(const eeprom_config_t *config);
#endif

#endif /* EEPROM_H */
