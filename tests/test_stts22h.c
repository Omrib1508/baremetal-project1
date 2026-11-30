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


/* Test initialization function */
static void test_init_ok(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_CTRL_REG] = 0x30;                                /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                       /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_HEX8(0x09, mock_registers[STTS22H_CTRL_REG]);         /* Assert  */
    TEST_ASSERT_EQUAL_INT(1, mock_i2c_bus.write_call_count);
}

static void test_init_returns_wrong_whoami_for_unknown_id(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = 0x55;                          /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                   /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_INVALID_WHOAMI, st);              /* Assert  */
    TEST_ASSERT_EQUAL_INT(0, mock_i2c_bus.write_call_count);
}

static void test_init_fails_on_bus_next_read_error(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_i2c_bus.fail_next_read = 1;                                        /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                       /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_BUS, st);                             /* Assert  */
    TEST_ASSERT_EQUAL_INT(0, mock_i2c_bus.write_call_count);
}

static void test_init_fails_on_bus_next_write_error(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_i2c_bus.fail_next_write = 1;                                       /* Arrange */

    stts22h_status_t st = stts22h_init(&stts22h_dev);                       /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_BUS, st);                             /* Assert  */
    TEST_ASSERT_EQUAL_INT(1, mock_i2c_bus.write_call_count);
}

static void test_init_fails_on_null_device(void)
{
    stts22h_status_t st = stts22h_init(NULL);                               /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_NULL, st);                           /* Assert  */
}

static void test_init_fails_on_null_read_function(void)
{
    stts22h_dev_t dev_with_null_read = stts22h_dev;
    dev_with_null_read.read_register = NULL;                                /* Arrange */

    stts22h_status_t st = stts22h_init(&dev_with_null_read);                /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_NULL, st);                           /* Assert  */
}

/* Test mode functions */
static void test_modes_start_one_shot(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_CTRL_REG] = 0x3C;                                /* Arrange */

    stts22h_status_t st = stts22h_start_one_shot(&stts22h_dev);             /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_HEX8(0x39, mock_registers[STTS22H_CTRL_REG]);         /* Assert  */
    TEST_ASSERT_EQUAL_INT(1, mock_i2c_bus.write_call_count);
}

static void test_modes_set_free_running_mode(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_CTRL_REG] = 0x39;                                /* Arrange */

    stts22h_status_t st = stts22h_set_free_running_mode(&stts22h_dev);      /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_HEX8(0x3C, mock_registers[STTS22H_CTRL_REG]);         /* Assert  */
    TEST_ASSERT_EQUAL_INT(1, mock_i2c_bus.write_call_count);
}

/* Test reading temperature functions */
static void test_read_room_temperature(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0x39;                          /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0x0A;                          /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    int16_t temperature;
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT16(2617, temperature);                            /* Assert  */
    TEST_ASSERT_EQUAL_INT(2, mock_i2c_bus.read_call_count);
}

static void test_read_negative_temperature(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0x18;                          /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0xFC;                          /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    int16_t temperature;
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT16(-1000, temperature);                           /* Assert  */
    TEST_ASSERT_EQUAL_INT(2, mock_i2c_bus.read_call_count);
}

static void test_read_temperature_minimum_boundary(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0x00;                          /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0x00;                          /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    int16_t temperature;
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT16(0, temperature);                                /* Assert  */
    TEST_ASSERT_EQUAL_INT(2, mock_i2c_bus.read_call_count);
}

static void test_read_temperature_maximum_boundary(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0xFF;                          /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0xFF;                          /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    int16_t temperature;
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT16(-1, temperature);                           /* Assert  */
    TEST_ASSERT_EQUAL_INT(2, mock_i2c_bus.read_call_count);
}

static void test_read_temperature_read_call_count(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_L_REG] = 0x39;                          /* Arrange */
    mock_registers[STTS22H_TEMP_OUT_H_REG] = 0x0A;                          /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    int16_t temperature;
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_EQUAL_INT(2, mock_i2c_bus.read_call_count);                 /* Assert  */
}

static void test_read_temperature_bus_error(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    int16_t temperature = 0x5555; /* Initialize to a known value */
    stts22h_init(&stts22h_dev);                                             /* Arrange */
    mock_i2c_bus.fail_next_read = 1;                                        /* Arrange */
    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, &temperature); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_BUS, st);                             /* Assert  */
    TEST_ASSERT_EQUAL_INT16(0x5555, temperature);                           /* Assert  */
}

static void test_read_temperature_null_pointer(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    stts22h_status_t st = stts22h_read_temperature(&stts22h_dev, NULL);     /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_ERR_NULL, st);                           /* Assert  */
}

static void test_status_true_when_busy_bit_set(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x01;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_busy;
    stts22h_status_t st = stts22h_is_busy(&stts22h_dev, &is_busy);          /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_TRUE(is_busy);                                              /* Assert  */
}

static void test_status_false_when_busy_bit_clear(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x06;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_busy;
    stts22h_status_t st = stts22h_is_busy(&stts22h_dev, &is_busy);          /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_FALSE(is_busy);                                             /* Assert  */
}

static void test_status_true_when_low_limit_exceeded(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x04;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_exceeded;
    stts22h_status_t st = stts22h_is_low_limit_exceeded(&stts22h_dev, &is_exceeded); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_TRUE(is_exceeded);                                           /* Assert  */
}

static void test_status_false_when_low_limit_not_exceeded(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x03;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_exceeded;
    stts22h_status_t st = stts22h_is_low_limit_exceeded(&stts22h_dev, &is_exceeded); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_FALSE(is_exceeded);                                          /* Assert  */
}

static void test_status_true_when_high_limit_exceeded(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x02;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_exceeded;
    stts22h_status_t st = stts22h_is_high_limit_exceeded(&stts22h_dev, &is_exceeded); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_TRUE(is_exceeded);                                           /* Assert  */
}

static void test_status_false_when_high_limit_not_exceeded(void)
{
    mock_registers[STTS22H_WHOAMI_REG] = STTS22H_WHOAMI_DEFAULT_VALUE;      /* Arrange */
    mock_registers[STTS22H_STATUS_REG] = 0x05;                              /* Arrange */
    stts22h_init(&stts22h_dev);                                             /* Arrange */

    bool is_exceeded;
    stts22h_status_t st = stts22h_is_high_limit_exceeded(&stts22h_dev, &is_exceeded); /* Act     */

    TEST_ASSERT_EQUAL_INT(STTS22H_OK, st);                                  /* Assert  */
    TEST_ASSERT_FALSE(is_exceeded);                                          /* Assert  */
}

/* Main function to run the tests */
int main(void) {
    UNITY_BEGIN();
    // Run init tests
    RUN_TEST(test_init_ok);
    RUN_TEST(test_init_returns_wrong_whoami_for_unknown_id);
    RUN_TEST(test_init_fails_on_bus_next_read_error);
    RUN_TEST(test_init_fails_on_bus_next_write_error);
    RUN_TEST(test_init_fails_on_null_device);
    RUN_TEST(test_init_fails_on_null_read_function);
    
    // Run modes tests (read-modifiy-write)
    RUN_TEST(test_modes_start_one_shot);
    RUN_TEST(test_modes_set_free_running_mode);

    // Run read temperature test
    RUN_TEST(test_read_room_temperature);
    RUN_TEST(test_read_temperature_read_call_count);
    RUN_TEST(test_read_temperature_bus_error);
    RUN_TEST(test_read_temperature_null_pointer);
    RUN_TEST(test_read_negative_temperature);
    RUN_TEST(test_read_temperature_minimum_boundary);
    RUN_TEST(test_read_temperature_maximum_boundary);

    // Run status tests
    RUN_TEST(test_status_true_when_busy_bit_set);
    RUN_TEST(test_status_false_when_busy_bit_clear);
    RUN_TEST(test_status_true_when_low_limit_exceeded);
    RUN_TEST(test_status_false_when_low_limit_not_exceeded);
    RUN_TEST(test_status_true_when_high_limit_exceeded);
    RUN_TEST(test_status_false_when_high_limit_not_exceeded);
    return UNITY_END();
}