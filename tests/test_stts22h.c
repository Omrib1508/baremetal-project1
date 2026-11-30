/* Test file for STTS22H Temperature Sensor Driver */
#include "unity.h"
#include "stts22h.h"
#include "mock_i2c.h"
#include <string.h>

/* Register addresses for STTS22H */
#define STT22H_ADDR 0x38

#define STTS22H_WHOAMI_REG 0x01
#define STTS22H_TEMP_H_LIMIT_REG 0x02
#define STTS22H_TEMP_L_LIMIT_REG 0x03
#define STTS22H_CTRL_REG 0x04
#define STTS22H_STATUS_REG 0x05
#define STTS22H_TEMP_OUT_L_REG 0x06
#define STTS22H_TEMP_OUT_H_REG 0x07

#define STTS22H_WHOAMI_DEFAULT_VALUE 0xA0

static uint8_t mock_registers[256]; // Mock register array for the STTS22H sensor
static mock_i2c_dev_t mock_i2c_bus; // Mock I2C device handle
static stts22h_dev_t stts22h_dev; // STTS22H device handle

/* Unity setup function, called before each test */
void setUp(void) {
    // Initialize the mock I2C device
    mock_i2c_init(&mock_i2c_bus);
    mock_i2c_bus.registers = mock_registers;
    mock_i2c_bus.num_registers = sizeof(mock_registers);

    // Initialize the STTS22H device handle
    stts22h_dev.ctx = &mock_i2c_bus;
    stts22h_dev.addr = STT22H_ADDR;
    stts22h_dev.read_register = mock_i2c_read;
    stts22h_dev.write_register = mock_i2c_write;

    // Set default register values for testing
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE; // Expected WHOAMI value
    mock_registers[STTS22H_TEMP_H_LIMIT_REG] = 0x00; // Default high temperature limit
    mock_registers[STTS22H_TEMP_L_LIMIT_REG] = 0x00; // Default low temperature limit
    mock_registers[STTS22H_CTRL_REG] = 0x00; // Default control register value
    mock_registers[STTS22H_STATUS_REG] = 0x00; // Default status register value
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0x00; // Default high temperature output value
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0x00; // Default low temperature output value
}

/* Unity teardown function, called after each test */
void tearDown(void) {
    // Reset the mock I2C device and registers
    mock_i2c_init(&mock_i2c_bus);
    memset(mock_registers, 0, sizeof(mock_registers));
}

static void test_init_returns_wrong_whoami_for_unknown_id(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = 0x55;                          /* Arrange */
    mock_registers[STTS22H_CTRL_REG] = 0x30;                            /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                   /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_INVALID_WHOAMI, st);              /* Assert  */
    TEST_ASSERT_EQUAL_INT(0, mock_i2c_bus.write_call_count);
}

static void test_init_ok(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_CTRL_REG] = 0x30;                                /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                       /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT(1, mock_i2c_bus.write_call_count);
}

/* Main function to run the tests */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_init_returns_wrong_whoami_for_unknown_id);
    RUN_TEST(test_init_ok);
    return UNITY_END();
}