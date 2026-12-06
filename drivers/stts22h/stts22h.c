/* STTS22H Temperature Sensor Driver  - This file contains the implementation for the STTS22H temperature sensor 
Author: Omri Ben-Shahar
Date: 2026-11-26
Description: Implementation for the STTS22H temperature sensor driver */

#include "stts22h.h"

#define STTS22H_WHOAMI_REG 0x01
#define STTS22H_TEMP_H_LIMIT_REG 0x02
#define STTS22H_TEMP_L_LIMIT_REG 0x03
#define STTS22H_CTRL_REG 0x04
#define STTS22H_STATUS_REG 0x05
#define STTS22H_TEMP_OUT_L_REG 0x06
#define STTS22H_TEMP_OUT_H_REG 0x07

#define STTS22H_WHOAMI_DEFAULT_VALUE 0xA0

#define STTS22H_CTRL_ONE_SHOT_BIT (1u << 0)
#define STTS22H_CTRL_FREE_RUNNING_BIT (1u << 2)
#define STTS22H_CTRL_ADD_INC_BIT (1u << 3)

#define STTS22H_STATUS_BUSY_BIT (1u << 0)
#define STTS22H_STATUS_OVER_THH_BIT (1u << 1)
#define STTS22H_STATUS_UNDER_THL_BIT (1u << 2)

// TODO: is_busy/is_low_limit_exceeded/is_high_limit_exceeded each issue their
// own STATUS read. If OVER_THH/UNDER_THL clear on read (check the datasheet's
// STATUS register description), calling them back-to-back can lose an event
// that happened between reads. Not yet confirmed either way.

/* Private helpers: forward-declared here (not in the header) because
 * `static` means "only this file", and a header is pasted into every
 * file that includes it. */
static stts22h_status_t stts22h_read_register(const stts22h_dev_t *dev, uint8_t reg, uint8_t *value, size_t len);
static stts22h_status_t stts22h_write_register(const stts22h_dev_t *dev, uint8_t reg, const uint8_t *value, size_t len);

// See stts22h.h for API docs.
stts22h_status_t stts22h_init(const stts22h_dev_t *dev) {
    stts22h_status_t status;
    uint8_t whoami;
    uint8_t ctrl_reg;

    if (dev == NULL) {
        return STTS22H_ERR_NULL; // Null pointer error
    }

    status = stts22h_read_register(dev, STTS22H_WHOAMI_REG, &whoami, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }
    if (whoami != STTS22H_WHOAMI_DEFAULT_VALUE) {
        return STTS22H_ERR_INVALID_WHOAMI; // WHOAMI value mismatch
    }
    
    // Deliberate direct write (not read-modify-write): init puts CTRL into a
    // known state, which also resets AVG, FREERUN and BDU to their datasheet
    // defaults. ONE_SHOT is set here on purpose so a conversion is already
    // in progress by the time the caller gets around to read_temperature().
    ctrl_reg = STTS22H_CTRL_ADD_INC_BIT | STTS22H_CTRL_ONE_SHOT_BIT;

    status = stts22h_write_register(dev, STTS22H_CTRL_REG, &ctrl_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if writing fails
    }
  
    return STTS22H_OK;
}

// Private helper: read `len` bytes starting at `reg` into caller's `value` buffer.
static stts22h_status_t stts22h_read_register(const stts22h_dev_t *dev, uint8_t reg, uint8_t *value, size_t len) {
    if (dev == NULL || value == NULL || dev->read_register == NULL) {
        return STTS22H_ERR_NULL; // Null pointer error
    }

    if (dev->read_register(dev->ctx, dev->addr, reg, value, len) != 0) {
        return STTS22H_ERR_BUS; // Error reading register
    }
    return STTS22H_OK;
}

// Private helper: write `len` bytes starting at `reg` from caller's `value` buffer.
static stts22h_status_t stts22h_write_register(const stts22h_dev_t *dev, uint8_t reg, const uint8_t *value, size_t len) {
    if (dev == NULL || value == NULL || dev->write_register == NULL) {
        return STTS22H_ERR_NULL; // Null pointer error
    }

    if (dev->write_register(dev->ctx, dev->addr, reg, value, len) != 0) {
        return STTS22H_ERR_BUS; // Error writing register
    }
    return STTS22H_OK;
}

// See stts22h.h for API docs.
stts22h_status_t stts22h_start_one_shot(const stts22h_dev_t *dev) {
    stts22h_status_t status;
    uint8_t ctrl_reg;

    // Read the current value of the CTRL register
    status = stts22h_read_register(dev, STTS22H_CTRL_REG, &ctrl_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    // Set the ONE_SHOT bit, clear the FREE_RUNNING bit
    ctrl_reg |= STTS22H_CTRL_ONE_SHOT_BIT;
    ctrl_reg &= (uint8_t)~STTS22H_CTRL_FREE_RUNNING_BIT;

    // Write back the modified value to the CTRL register
    status = stts22h_write_register(dev, STTS22H_CTRL_REG, &ctrl_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if writing fails
    }

    return STTS22H_OK;
}

// See stts22h.h for API docs.
stts22h_status_t stts22h_set_free_running_mode(const stts22h_dev_t *dev) {
    stts22h_status_t status;
    uint8_t ctrl_reg;

    // Read the current value of the CTRL register
    status = stts22h_read_register(dev, STTS22H_CTRL_REG, &ctrl_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    // Set the FREE_RUNNING bit, clear the ONE_SHOT bit
    ctrl_reg |= STTS22H_CTRL_FREE_RUNNING_BIT;
    ctrl_reg &= (uint8_t)~STTS22H_CTRL_ONE_SHOT_BIT;

    // Write back the modified value to the CTRL register
    status = stts22h_write_register(dev, STTS22H_CTRL_REG, &ctrl_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if writing fails
    }

    return STTS22H_OK;
}

// See stts22h.h for API docs.
stts22h_status_t stts22h_is_busy(const stts22h_dev_t *dev, bool *is_busy) {
    uint8_t status_reg;
    stts22h_status_t status;

    if (is_busy == NULL) {
        return STTS22H_ERR_NULL;
    }

    status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_BUSY_BIT) {
        *is_busy = true; // Sensor is busy
    } else {
        *is_busy = false; // Sensor is not busy
    }
    return STTS22H_OK;
}

// See stts22h.h for API docs.
stts22h_status_t stts22h_is_low_limit_exceeded(const stts22h_dev_t *dev, bool *is_exceeded) {
    uint8_t status_reg;
    stts22h_status_t status;

    if (is_exceeded == NULL) {
        return STTS22H_ERR_NULL;
    }

    status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_UNDER_THL_BIT) {
        *is_exceeded = true; // Low limit exceeded
    } else {
        *is_exceeded = false; // Low limit not exceeded
    }
    return STTS22H_OK;
}


// See stts22h.h for API docs.
stts22h_status_t stts22h_is_high_limit_exceeded(const stts22h_dev_t *dev, bool *is_exceeded) {
    uint8_t status_reg;
    stts22h_status_t status;

    if (is_exceeded == NULL) {
        return STTS22H_ERR_NULL;
    }

    status = stts22h_read_register(dev, STTS22H_STATUS_REG, &status_reg, 1);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }

    if (status_reg & STTS22H_STATUS_OVER_THH_BIT) {
        *is_exceeded = true; // High limit exceeded
    } else {
        *is_exceeded = false; // High limit not exceeded
    }
    return STTS22H_OK;
}

// See stts22h.h for API docs.
stts22h_status_t stts22h_read_temperature(const stts22h_dev_t *dev, int16_t *temperature) {
    uint8_t temp[2];
    uint8_t temp_l, temp_h;
    stts22h_status_t status;

    if (temperature == NULL) {
        return STTS22H_ERR_NULL;
    }

    // Read the low byte of the temperature
    status = stts22h_read_register(dev, STTS22H_TEMP_OUT_L_REG, temp, 2);
    if (status != STTS22H_OK) {
        return status; // Return error if reading fails
    }
    temp_l = (uint8_t)(temp[0] & 0xFF); // Extract low byte
    temp_h = (uint8_t)(temp[1] & 0xFF); // Extract high byte

    // Combine the two bytes into a single 16-bit value
    *temperature = (int16_t)((temp_h << 8) | temp_l);
    return STTS22H_OK;
}