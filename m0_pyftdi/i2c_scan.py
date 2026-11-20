# This page is part of pyftdi, a Python package to control FTDI devices. It will scan the I2C bus 
# for connected devices and print their addresses. The STTS22H sparkfun sensor is a temperature 
# sensor that can be connected to the I2C bus. The script will check if the sensor is 
# connected and print its address if found.

import pyftdi.i2c as i2c
import pyftdi.usbtools as usbtools
import logging

import usb

logging.getLogger("pyftdi.i2c").setLevel(logging.ERROR)  # Set pyftdi logging to ERROR to reduce verbosity
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

# pyftdi.usbtools.UsbTools.find_all() enumerates every USB device sharing
# FTDI's vendor ID (0x0403) - including other FTDI-chip-based hardware on
# the same bus, such as a Digilent Analog Discovery - before it narrows
# candidates down to the one requested in the URL. UsbTools.get_string()
# only guards against UnicodeDecodeError, so a device that can't be opened
# by the libusb backend (e.g. bound to a vendor-specific driver instead of
# WinUSB/libusbK, as Digilent's Adept driver is) raises NotImplementedError
# and crashes the whole scan before it ever reaches the intended device.
# Patch it to skip devices it can't read instead of aborting.
_original_get_string = usbtools.UsbTools.get_string.__func__


def _tolerant_get_string(cls, device, stridx):
    try:
        return _original_get_string(cls, device, stridx)
    except (usb.core.USBError, NotImplementedError) as e:
        logger.debug(
            f"Skipping unreadable USB string descriptor on "
            f"{device.idVendor:04x}:{device.idProduct:04x}: {e}"
        )
        return ''


usbtools.UsbTools.get_string = classmethod(_tolerant_get_string)


class I2CScanner:
    def __init__(self, url):
        """ A class to scan the I2C bus for connected devices and print their addresses."""
        self.url = url
        self.i2c = i2c.I2cController()
        self.devices = []


    
    def configure(self, frequency=100E3):
        """ Configure the I2C controller with the specified frequency (default is 100 kHz). """
        try:
            self.i2c.configure(self.url, frequency=frequency)
            logger.info(f"I2C controller configured at {frequency/1E3} kHz")
        except Exception as e:
            logger.error(f"Error configuring I2C controller: {e}")
            raise

    def find_ftdi_by_serial(self, serial="FT83HH4I"):
        """ Find an FTDI device by its serial number.

        Only FTDI-vendored devices (idVendor 0x0403) are inspected, so other
        hardware on the bus - e.g. a Digilent Analog Discovery connected in
        parallel - is never touched. Each candidate's serial is read inside
        its own try/except so that a single device raising a USBError (for
        example because no libusb-compatible WinUSB/libusbK driver is bound
        to it on Windows) is skipped instead of aborting the whole scan.
        """
        try:
            devices = usb.core.find(find_all=True, idVendor=0x0403)
        except Exception as e:
            logger.error(f"Error enumerating USB devices: {e}")
            raise

        for dev in devices:
            try:
                if dev.iSerialNumber == 0:
                    continue  # device exposes no serial string descriptor
                usb_serial = usb.util.get_string(dev, dev.iSerialNumber)
            except usb.core.USBError as e:
                logger.debug(
                    f"Skipping device {dev.idVendor:04x}:{dev.idProduct:04x} "
                    f"(could not read serial: {e})"
                )
                continue

            if usb_serial == serial:
                logger.info(f"Found FTDI device with serial: {usb_serial}")
                return dev

        logger.warning(f"No FTDI device found with serial number {serial!r}.")
        return None

    
    def scan(self):
        """ Scan the I2C bus for devices and store their addresses in the devices list. """
        logger.info("Scanning I2C bus for devices...")
        for address in range(0x08, 0x78):  # Valid I2C addresses range from 0x08 to 0x77
            try:
                self.i2c.get_port(address).read(1)  # Attempt to read one byte from the device
                self.devices.append(address)
            except i2c.I2cNackError:
                logger.debug(f"No device at address 0x{address:02X}")
                continue  # No device at this address, continue scanning

        if self.devices:
            logger.info("Found I2C devices at addresses:")
            for addr in self.devices:
                logger.info(f" - 0x{addr:02X}")
        else:
            logger.info("No I2C devices found.")


    
    def print_found_devices(self):
        """ Print the addresses of the found I2C devices in a grid format. """
        print("      " + " ".join(f"{i:x}  " for i in range(0, 0x10)))

        for row in range(0, 0x80, 0x10):
            print(f"{row:02x}: ", end="")
            for col in range(0, 0x10):
                address = row + col
                if address < 0x08 or address > 0x77:
                    cell = "   "  # Invalid address range
                elif address in self.devices:
                    cell = f" {address:02X}"  # Device found at this address
                else:
                    cell = " --"  # No device at this address
                print(f" {cell}", end="")  # Print the cell value
            print()  # Print a newline at the end of each row

    def terminate(self):
        """ Terminate the I2C controller to free up resources. """
        self.i2c.terminate()


if __name__ == "__main__":
    url = "ftdi://ftdi:2232:FT83HH4I/1"  # Replace with your FTDI device URL
    scanner = I2CScanner(url)  # Initialize the scanner
    if scanner.find_ftdi_by_serial() is None:
        raise SystemExit(
            "FTDI device FT83HH4I not found - check the USB connection and "
            "that a libusb driver (e.g. via Zadig) is bound to it."
        )
    scanner.configure(frequency=100E3)  # Set the I2C frequency to 100 kHz
    try:
        scanner.scan()  # Scan the I2C bus for devices
        scanner.print_found_devices()  # Print the found device addresses
    finally:
        scanner.terminate()  # Ensure the I2C controller is terminated
  