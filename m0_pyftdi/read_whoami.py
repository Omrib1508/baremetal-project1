from i2c_scan import I2CScanner
import logging

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

STTS22H_ADDRESS = 0x38  # I2C address of the STTS22H sensor
WHOAMI_REGISTER = 0x01  # WHOAMI register address for the STTS22H sensor
DEFAULT_WHOAMI_VALUE = 0xA0  # Expected WHOAMI value for the STTS22H sensor

def read_whoami(scanner):
    """ Read the WHOAMI register from the I2C device at address 0x38. """

    try:
        port = scanner.i2c.get_port(STTS22H_ADDRESS)
        whoami_value = port.read_from(WHOAMI_REGISTER, 1)  # Read 1 byte from the WHOAMI register
        logger.info(f"WHOAMI value from device at address 0x{STTS22H_ADDRESS:02X}: 0x{whoami_value[0]:02X}")
        return whoami_value[0]  # Return the WHOAMI value as an integer
    except Exception as e:
        logger.error(f"Error reading WHOAMI register: {e}")


if __name__ == "__main__":
    # Create an instance of I2CScanner and perform the scan and WHOAMI read
    scanner = I2CScanner("ftdi://ftdi:2232:FT83HH4I/1")
    scanner.configure(frequency=100E3)  # Configure the I2C controller at 100 kHz
    try:
        scanner.scan()  # Scan the I2C bus for devices
        whoami = read_whoami(scanner)  # Read the WHOAMI register from the STTS22H sensor
        if whoami == DEFAULT_WHOAMI_VALUE:
            logger.info("PASS: WHOAMI value matches the expected value.")
        else:
            logger.warning("FAIL: WHOAMI value does not match the expected value.")
    finally:
        scanner.terminate()  # Ensure the I2C controller is terminated to free up resources