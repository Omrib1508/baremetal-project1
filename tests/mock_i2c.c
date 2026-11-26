/* Mock I2C implementation for testing any I2C-based driver
 * Author: Omri Ben-Shahar
 * Date: 2026-11-26
 * Description: This file provides a mock implementation of I2C functions for testing purposes. It allows for simulating I2C communication without requiring actual hardware.
 */
#include "mock_i2c.h"

// Mock I2C functions
int mock_i2c_init(mock_i2c_dev_t *dev) {
    if (dev == NULL) {
        return -1; // Error: null pointer
    }
    dev->registers = NULL;
    dev->num_registers = 0;
    dev->fail_next_read = 0;
    dev->fail_next_write = 0;
    dev->read_call_count = 0;
    dev->write_call_count = 0;
    return 0; // Success
}

/* See mock_i2c.h for function documentation */
int mock_i2c_read(void *ctx, uint8_t addr, uint8_t reg, uint8_t *data, size_t len) {
    mock_i2c_dev_t *dev = (mock_i2c_dev_t *)ctx;
    size_t i;
    (void)addr; // Suppress unused variable warning
    (void)reg; // Suppress unused variable warning

    if (dev == NULL || data == NULL) {
        return -1; // Error: null pointer
    }

    dev->read_call_count++;
    if (dev->fail_next_read) {
        dev->fail_next_read = 0; // Reset the fail flag
        return -1; // Simulate read failure
    }
    for (i = 0; i < len; i++) {
        if (i < dev->num_registers) {
            data[i] = dev->registers[i]; // Return mock register value
        } else {
            data[i] = 0xFF; // Return default value for out-of-bounds
        }
    }
    return 0;
}

int mock_i2c_write(void *ctx, uint8_t addr, uint8_t reg, const uint8_t *data, size_t len) {
    mock_i2c_dev_t *dev = (mock_i2c_dev_t *)ctx;
    size_t i;
    (void)addr; // Suppress unused variable warning
    (void)reg; // Suppress unused variable warning

    if (dev == NULL || data == NULL) {
        return -1; // Error: null pointer
    }

    dev->write_call_count++;
    if (dev->fail_next_write) {
        dev->fail_next_write = 0; // Reset the fail flag
        return -1; // Simulate write failure
    }
    for (i = 0; i < len; i++) {
        if (i < dev->num_registers) {
            dev->registers[i] = data[i]; // Update mock register value
        }
    }
    return 0;
}