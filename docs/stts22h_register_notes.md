# STTS22H Datasheet cheat sheet #

## Pinout ##
1. VDD - 3
2. GND - 5
3. SDA - 6
4. SCL - 1
5. ADDR - 4
6. INT - 2

## I2C Address ##
1. ADDR conntect to VDD - W: 0x70 R: 0x71
2. ADDR conntect to VDD with 15kOhm - W: 0x78 R: 0x79
3. ADDR conntect to VDD with 56kOhm - W: 0x7C R: 0x7D
4. ADDR conntect to GND - W: 0x7E R: 0x7F

## Register Map ##
1. WHOAMI - 0x01 (RO)
2. CTRL - 0x04 (RW): 0-ONE_SHOT, 1-TIMEOUT_DIS, 2-FREERUN, 3-IF_ADD_INC, 4-AVG0, 5-AVG1, 6-BDU, 7-LOW_ODR_START
3. TEMP_L_OUT 0x06 (RO) - 8 LSB bits
4. TEMP_H_OUT 0x07 (RO) - 8 MSB bits
5. TEMP_H_LIMIT 0x02 (RW) - 8 LSB bits
6. TEMP_L_LIMIT 0x03 (RW) - 8 LSB bits
7. STATUS 0x04 (RO) - 0-BUSY, 1-OVER_THH, 2-UNDER_THL

TEMP_H_LIMIT - unsigned value, TH = (TEMP_H_LIMIT - 63) * 0.64C, 0x00 is disabled
TEMP_L_LIMIT - unsigned value, TH = (TEMP_L_LIMIT - 63) * 0.64C, 0x00 is disabled
CTRL 	- LOW_ODR_START: Enables 1Hz
		- BDU: default 0,if 1 to read TEMP_L_OUT.
		- AVG[1:0]: set number of averages configuration. when free mode, bits set ODR.
		- IF_ADD_INC: 1 to address increment.
		- FREERUN: enable freerun.
		- TIMEOUT_DIS: 1 to timeout function of SMBus is disabled.
		- ONE_SHOTL 1 to new one-shot temperature acqusition.
STATUS 	- UNDER_THL: 0 - Low limit isn't exceeded or disable. 1 - exceeded.
		- OVER_THH: 0 - High limit isn't exceeded or disable. 1 - exceeded.
		- BUSY: 0 - sensor free, 1 - is busy.
		
## How to read Temperature ##
scaling_factor = 100 LSB/C
Temp_val = TEMP_H_OUT & TEMP_L_OUT
if Temp_val < 2^15:
	Temperature = Temp_val / scaling_factor
else:
	Temp_val = (Temp_val - 2^16)/ scaling_factor