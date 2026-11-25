/* STTS22H Temperature Sensor Driver  - This file contains the implementation for the STTS22H temperature sensor 
Author: Omri Ben-Shahar
Date: 2023-10-01
Description: Implementation for the STTS22H temperature sensor driver */
#include "stts22h.h"

#define STTS22H_ADDRESS 0x38

#define STTS22H_WHOAMI_REG 0x01
#define STTS22H_TEMP_H_LIMIT_REG 0x02
#define STTS22H_TEMP_L_LIMIT_REG 0x03
#define STTS22H_CTRL_REG 0x04
#define STTS22H_STATUS_REG 0x05
#define STTS22H_TEMP_OUT_L_REG 0x06
#define STTS22H_TEMP_OUT_H_REG 0x07

#define STTS22H_WHOAMI_DEFAULT_VALUE 0xA0
#define STTS22H_CTRL_ONE_SHOT_BIT 0x01
#define STTS22H_CTRL_FREE_RUNNING_BIT 0x04
#define STTS22H_CTRL_ADD_INC_BIT 0x08

#define STTS22H_STATUS_BUSY_BIT 0x01
#define STTS22H_STATUS_OVER_THH_BIT 0x02
#define STTS22H_STATUS_UNDER_THL_BIT 0x04


/* Initialize the STTS22H sensor
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
 */
stts22h_status_t stts22h_init(stts22h_dev_t *dev) {
    uint8_t whoami;

    if (dev->read_register(dev->ctx, dev->addr, STTS22H_WHOAMI_REG, &whoami, 1) != 0) {
        return STTS22H_ERR_BUS; // Error reading WHOAMI register
    }
    if (whoami != STTS22H_WHOAMI_DEFAULT_VALUE) {
        return STTS22H_ERR_INVALID_PARAM; // WHOAMI value mismatch
    }
    if (dev->write_register(dev->ctx, dev->addr, STTS22H_CTRL_REG, (uint8_t[]){STTS22H_CTRL_ADD_INC_BIT}, 1) != 0) {
        return STTS22H_ERR_BUS; // Error writing to CTRL register
    }

    return STTS22H_OK;
}

/* Read a register from the STTS22H sensor
 * @param dev: Pointer to the device structure
 * @param reg: Register address to read
 * @param value: Pointer to store the read value
 * @return: Status of the operation
 */
stts22h_status_t stts22h_read_register(stts22h_dev_t *dev, uint8_t reg, uint8_t *value) {
    uint8_t data;
    
    if (dev == NULL || value == NULL) {
        return STTS22H_ERR_NULL; // Null pointer error
    }

    if (dev->read_register(dev->ctx, dev->addr, reg, &data, 1) != 0) {
        return STTS22H_ERR_BUS; // Error reading register
    }
    *value = data;
    return STTS22H_OK;
}

/* Write a register to the STTS22H sensor
 * @param dev: Pointer to the device structure
 * @param reg: Register address to write
 * @param value: Pointer to the value to write
 * @return: Status of the operation
 */
stts22h_status_t stts22h_write_register(stts22h_dev_t *dev, uint8_t reg, const uint8_t *value) {
    if (dev == NULL || value == NULL) {
        return STTS22H_ERR_NULL; // Null pointer error
    }

    if (dev->write_register(dev->ctx, dev->addr, reg, value, 1) != 0) {
        return STTS22H_ERR_BUS; // Error writing register
    }
    return STTS22H_OK;
}

/* Set the STTS22H sensor to one-shot mode
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
 */
stts22h_status_t stts22h_set_one_shot_mode(stts22h_dev_t *dev) {
    uint8_t ctrl_reg;
    uint8_t disable_fr_mask = 0xFF; // Value to disable free-running mode

    // Read the current value of the CTRL register
    stts22h_status_t status = stts22h_read_register(dev, STTS22H_CTRL_REG, &ctrl_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    // Set the ONE_SHOT bit
    ctrl_reg |= STTS22H_CTRL_ONE_SHOT_BIT;
    disable_fr_mask ^= STTS22H_CTRL_FREE_RUNNING_BIT; // Clear the free-running bit in the mask
    ctrl_reg &= disable_fr_mask; // Apply the mask to disable free-running mode

    // Write back the modified value to the CTRL register
    status = stts22h_write_register(dev, STTS22H_CTRL_REG, &ctrl_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if writing fails
    }

    return STTS22H_OK;
}

/* Set the STTS22H sensor to free-running mode
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
*/
stts22h_status_t stts22h_set_free_running_mode(stts22h_dev_t *dev) {
    uint8_t ctrl_reg;
    uint8_t disable_os_mask = 0xFF; // Value to disable one-shot mode

    // Read the current value of the CTRL register
    stts22h_status_t status = stts22h_read_register(dev, STTS22H_CTRL_REG, &ctrl_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    // Set the FREE_RUNNING bit
    ctrl_reg |= STTS22H_CTRL_FREE_RUNNING_BIT;
    disable_os_mask ^= STTS22H_CTRL_ONE_SHOT_BIT; // Clear the one-shot bit in the mask
    ctrl_reg &= disable_os_mask; // Apply the mask to disable one-shot mode

    // Write back the modified value to the CTRL register
    status = stts22h_write_register(dev, STTS22H_CTRL_REG, &ctrl_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if writing fails
    }

    return STTS22H_OK;
}

/* Check the STTS22H status is busy or not
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
 */
stts22h_status_t stts22h_is_busy(stts22h_dev_t *dev) {
    uint8_t status_reg;
    stts22h_status_t status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_BUSY_BIT) {
        return STTS22H_ERR_TIMEOUT; // Sensor is busy
    }
    return STTS22H_OK; // Sensor is not busy
}

/* Check if the STTS22H sensor low limit temperature threshold is exceeded
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
 */
stts22h_status_t stts22h_is_low_limit_exceeded(stts22h_dev_t *dev) {
    uint8_t status_reg;
    stts22h_status_t status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_UNDER_THL_BIT) {
        return STTS22H_LOW_LIMIT_EXCEEDED; // Low limit exceeded
    }
    return STTS22H_OK; // Low limit not exceeded
}

/* Check if the STTS22H sensor high limit temperature threshold is exceeded
 * @param dev: Pointer to the device structure
 * @return: Status of the operation
 */
stts22h_status_t stts22h_is_high_limit_exceeded(stts22h_dev_t *dev) {
    uint8_t status_reg;
    stts22h_status_t status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_OVER_THH_BIT) {
        return STTS22H_HIGH_LIMIT_EXCEEDED; // High limit exceeded
    }
    return STTS22H_OK; // High limit not exceeded
}

/* Read the temperature from the STTS22H sensor
 * @param dev: Pointer to the device structure
 * @param temperature: Pointer to store the read temperature value (in 1/256 degrees Celsius)
 * @return: Status of the operation
 */
stts22h_status_t stts22h_read_temperature(stts22h_dev_t *dev, int16_t *temperature) {
    uint16_t temp;
    uint8_t temp_l, temp_h;
    stts22h_status_t status;

    // Read the low byte of the temperature
    status = stts22h_read_register(dev, STTS22H_TEMP_OUT_L_REG, &temp);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }
    temp_l = (uint8_t)(temp & 0xFF); // Extract low byte
    temp_h = (uint8_t)((temp >> 8) & 0xFF); // Extract high byte

    // Combine the two bytes into a single 16-bit value
    *temperature = (int16_t)((temp_h << 8) | temp_l);
    return STTS22H_OK;
}