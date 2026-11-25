# This file will read the temperature from a STTS22H sensor using the PyFtdi library and I2C communication.

from i2c_scan import I2CScanner
from read_whoami import read_whoami
import logging
import time

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

STTS22H_ADDRESS = 0x38  # I2C address of the STTS22H sensor

CTRL_REGISTER = 0x04  # Control register address for the STTS22H sensor
STATUS_REGISTER = 0x05  # Status register address for the STTS22H sensor
TEMP_L_OUT_REGISTER = 0x06  # Temperature low output register address for the STTS22H sensor
TEMP_H_OUT_REGISTER = 0x07  # Temperature high output register address for the STTS22H sensor

WHOAMI_DEFAULT_VALUE = 0xA0  # Expected WHOAMI value for the STTS22H sensor

# CTRL register bit masks. ONE_SHOT is a command bit the sensor clears itself
# after each measurement; IF_ADD_INC is a configuration bit that must stay
# set, so it is only written once at init via read-modify-write.
CTRL_ONE_SHOT = 1 << 0
CTRL_IF_ADD_INC = 1 << 3

STATUS_BUSY_BIT = 1 << 0  # Bit position for the busy status in the STATUS register


def read_register(scanner, register_address, num_bytes):
    """ Read a specified number of bytes from a given register address of the I2C device. """
    try:
        port = scanner.i2c.get_port(STTS22H_ADDRESS)
        data = port.read_from(register_address, num_bytes)
        logger.info(f"Data read from register 0x{register_address:02X}: 0x{' '.join(f'{b:02X}' for b in data)}")
        return data
    except Exception as e:
        logger.error(f"Error reading register 0x{register_address:02X}: {e}")
        return None


def write_register(scanner, register_address, data):
    """ Write data to a specified register address of the I2C device. """
    try:
        port = scanner.i2c.get_port(STTS22H_ADDRESS)
        port.write_to(register_address, data)
        logger.info(f"Data written to register 0x{register_address:02X}: 0x{' '.join(f'{b:02X}' for b in data)}")
        return True
    except Exception as e:
        logger.error(f"Error writing to register 0x{register_address:02X}: {e}")
        return None


def set_ctrl_bits(scanner, mask):
    """ Read-modify-write the CTRL register, setting the bits in mask without disturbing others. """
    current = read_register(scanner, CTRL_REGISTER, 1)
    if current is None:
        logger.error("Failed to read CTRL register for read-modify-write.")
        return None

    new_value = current[0] | mask
    if not write_register(scanner, CTRL_REGISTER, [new_value]):
        logger.error("Failed to write new CTRL value.")
        return None
    return new_value


def wait_until_busy_clear(scanner, timeout=1.0):
    """ Wait until the busy bit in the status register clears or until timeout. """
    start_time = time.monotonic()
    while time.monotonic() - start_time < timeout:
        status = read_register(scanner, STATUS_REGISTER, 1)
        logger.debug(f"Status register value: 0x{status[0]:02X}" if status else "Failed to read status register.")
        if status and (status[0] & STATUS_BUSY_BIT == 0):
            return True
        time.sleep(0.01)  # Sleep for 10 ms before checking again
    logger.warning("Timeout waiting for busy to clear.")
    return False


def init_sensor(scanner):
    """ Verify WHOAMI and enable auto-increment mode in the CTRL register, once. """
    whoami = read_whoami(scanner)
    if whoami is None:
        logger.error("Failed to read WHOAMI register.")
        return False
    if whoami != WHOAMI_DEFAULT_VALUE:
        logger.error(f"Unexpected WHOAMI value: 0x{whoami:02X}")
        return False

    if set_ctrl_bits(scanner, CTRL_IF_ADD_INC) is None:
        logger.error("Failed to enable IF_ADD_INC in CTRL register.")
        return False
    return True


def read_temperature(scanner):
    """ Read the temperature from the STTS22H sensor. """
    # Set the ONE_SHOT bit to start a measurement (IF_ADD_INC stays set via read-modify-write)
    if set_ctrl_bits(scanner, CTRL_ONE_SHOT) is None:
        logger.error("Failed to set ONE_SHOT bit in CTRL register.")
        return None

    if not wait_until_busy_clear(scanner):
        logger.error("Sensor still busy after timeout.")
        return None

    # Read TEMP_L and TEMP_H in a single transaction (pointer auto-increments)
    data = read_register(scanner, TEMP_L_OUT_REGISTER, 2)
    if data is None or len(data) < 2:
        logger.error("Failed to read temperature registers.")
        return None

    return data[0], data[1]


def convert_to_celsius(temp_l, temp_h):
    """ Convert the raw temperature data to Celsius. """
    # Combine the low and high bytes to form a 16-bit signed integer
    raw_temp = (temp_h << 8) | temp_l
    if raw_temp < 0x8000:  # If the value is positive
        celsius = raw_temp / 100.0
    else:  # If the value is negative (two's complement)
        celsius = (raw_temp - 0x10000) / 100.0

    return celsius


if __name__ == "__main__":
    # Create an instance of I2CScanner and perform the scan and temperature read
    scanner = I2CScanner("ftdi://ftdi:2232:FT83HH4I/1")
    scanner.configure(frequency=100E3)  # Configure the I2C controller at 100 kHz
    try:
        if not init_sensor(scanner):
            exit(1)

        for _ in range(10):  # Read temperature 10 times
            result = read_temperature(scanner)  # Read the temperature from the STTS22H sensor
            if result is not None:
                temp_l, temp_h = result
                celsius = convert_to_celsius(temp_l, temp_h)
                logger.info(f"Temperature: {celsius:.2f} C")
                time.sleep(1)  # Wait for 1 second before the next reading
            else:
                logger.error("Failed to read temperature.")
    finally:
        scanner.terminate()  # Ensure the I2C controller is terminated to free up resources
