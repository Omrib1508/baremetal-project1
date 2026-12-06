/* STTS22H Temperature Sensor Driver header file */

#ifndef STTS22H_H
#define STTS22H_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* ---- Status Codes ---- */
typedef enum {
    STTS22H_OK = 0,
    STTS22H_ERR_BUS = 1,
    STTS22H_ERR_TIMEOUT = 2,
    STTS22H_ERR_INVALID_WHOAMI = 3,
    STTS22H_ERR_INVALID_PARAM = 4,
    STTS22H_ERR_NULL = 7
} stts22h_status_t;

/* ---- Bus Interface Functions ---- */
typedef int (*stts22h_read_reg_t)(void *ctx, uint8_t addr, uint8_t reg, uint8_t *data, size_t len);
typedef int (*stts22h_write_reg_t)(void *ctx, uint8_t addr, uint8_t reg, const uint8_t *data, size_t len);

/* ---- Device Handle ---- */
typedef struct {
    void *ctx; // Context for the communication interface (e.g., I2C handle)
    uint8_t addr; // I2C address of the STTS22H sensor
    stts22h_read_reg_t read_register;
    stts22h_write_reg_t write_register;
} stts22h_dev_t;

/* ---- Function Prototypes ---- */

/* Initialize the STTS22H sensor: verify WHOAMI, then put CTRL into a known
 * state (IF_ADD_INC on, a one-shot conversion started).
 * @param dev: pointer to the device handle
 * @return: STTS22H_OK, STTS22H_ERR_NULL, STTS22H_ERR_BUS or
 *          STTS22H_ERR_INVALID_WHOAMI
 */
stts22h_status_t stts22h_init(const stts22h_dev_t *dev);

/* Trigger a single one-shot temperature conversion.
 * @param dev: pointer to the device handle
 * @return: status of the operation
 */
stts22h_status_t stts22h_start_one_shot(const stts22h_dev_t *dev);

/* Switch the sensor into continuous free-running conversion.
 * @param dev: pointer to the device handle
 * @return: status of the operation
 */
stts22h_status_t stts22h_set_free_running_mode(const stts22h_dev_t *dev);

/* Check whether a conversion is currently in progress.
 * @param dev: pointer to the device handle
 * @param is_busy: out-param, set to true if a conversion is in progress
 * @return: status of the operation
 */
stts22h_status_t stts22h_is_busy(const stts22h_dev_t *dev, bool *is_busy);

/* Read the latest temperature conversion result.
 * @param dev: pointer to the device handle
 * @param temperature: out-param, temperature in 1/100 degree Celsius units
 * @return: status of the operation
 */
stts22h_status_t stts22h_read_temperature(const stts22h_dev_t *dev, int16_t *temperature);

/* Check whether the low temperature limit has been exceeded.
 * @param dev: pointer to the device handle
 * @param is_exceeded: out-param, set to true if the low limit is exceeded
 * @return: status of the operation
 */
stts22h_status_t stts22h_is_low_limit_exceeded(const stts22h_dev_t *dev, bool *is_exceeded);

/* Check whether the high temperature limit has been exceeded.
 * @param dev: pointer to the device handle
 * @param is_exceeded: out-param, set to true if the high limit is exceeded
 * @return: status of the operation
 */
stts22h_status_t stts22h_is_high_limit_exceeded(const stts22h_dev_t *dev, bool *is_exceeded);

#endif /* STTS22H_H */