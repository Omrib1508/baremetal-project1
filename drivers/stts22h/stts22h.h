/* STTS22H Temperature Sensor Driver */
#ifndef STTS22H_H
#define STTS22H_H

#include <stdint.h>
#include <stddef.h>

#define STTS22H_CTRL_REG1_DEFAULT 0x00

/* ---- Status Codes ---- */
typedef enum {
    STTS22H_OK = 0,
    STTS22H_ERR_BUS = 1,
    STTS22H_ERR_TIMEOUT = 2,
    STTS22H_ERR_INVALID_PARAM = 3,
    STTS22H_LOW_LIMIT_EXCEEDED = 4,
    STTS22H_HIGH_LIMIT_EXCEEDED = 5,
    STTS22H_ERR_NULL = 6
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
stts22h_status_t stts22h_init(stts22h_dev_t *dev);
stts22h_status_t stts22h_read_register(stts22h_dev_t *dev, uint8_t reg, uint8_t *value);
stts22h_status_t stts22h_write_register(stts22h_dev_t *dev, uint8_t reg, const uint8_t *value);
stts22h_status_t stts22h_set_one_shot_mode(stts22h_dev_t *dev);
stts22h_status_t stts22h_set_free_running_mode(stts22h_dev_t *dev);
stts22h_status_t stts22h_is_busy(stts22h_dev_t *dev);
stts22h_status_t stts22h_read_temperature(stts22h_dev_t *dev, int16_t *temperature);
stts22h_status_t stts22h_is_low_limit_exceeded(stts22h_dev_t *dev);
stts22h_status_t stts22h_is_high_limit_exceeded(stts22h_dev_t *dev);

#endif /* STTS22H_H */