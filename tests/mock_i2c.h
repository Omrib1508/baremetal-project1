/* Mock I2C interface for testing header */

#ifndef MOCK_I2C_H
#define MOCK_I2C_H

#include <stddef.h>
#include <stdint.h>

/* ---- Mock I2C interface Structure ---- */
typedef struct {
    uint8_t addr; // I2C address of the mock device
    uint8_t *registers; // Pointer to an array representing device registers
    size_t num_registers; // Number of registers in the mock device
    int fail_next_read; // If non-zero, the next read will fail
    int fail_next_write; // If non-zero, the next write will fail
    int read_call_count; // Count of read calls made
    int write_call_count; // Count of write calls made
} mock_i2c_dev_t;

/* ---- Mock I2C Function Prototypes ---- */
/* Initialize the mock I2C device.
 * @return: 0 on success, non-zero on failure
 */
int mock_i2c_init(mock_i2c_dev_t *dev);

/* Mock read function simulating I2C read operation.
 * @param ctx: pointer to the mock device context
 * @param addr: I2C address of the device
 * @param reg: register address to read from
 * @param data: pointer to buffer to store read data
 * @param len: number of bytes to read
 * @return: 0 on success, non-zero on failure
 */
int mock_i2c_read(void *ctx, uint8_t addr, uint8_t reg, uint8_t *data, size_t len);

/* Mock write function simulating I2C write operation.
 * @param ctx: pointer to the mock device context
 * @param addr: I2C address of the device
 * @param reg: register address to write to
 * @param data: pointer to buffer containing data to write
 * @param len: number of bytes to write
 * @return: 0 on success, non-zero on failure
 */
int mock_i2c_write(void *ctx, uint8_t addr, uint8_t reg, const uint8_t *data, size_t len);

#endif /* MOCK_I2C_H */