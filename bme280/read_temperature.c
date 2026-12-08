#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

/* Read 'len' registers starting at 'reg' */
static int read_regs(int fd, uint8_t reg, uint8_t *buf, int len) {
	if (write(fd, &reg, 1) != 1) {
		perror("write register address");
		return -1;
	}
	if (read(fd, buf, len) != len) {
		perror("read register data");
		return -1;
	}
	return 0;
}

/* Write one byte 'value' into register 'reg' */
static int write_reg(int fd, uint8_t reg, uint8_t value) {
	uint8_t buf[2] = { reg, value };

	if (write(fd, buf, 2) != 2) {
		perror("write register");
		return -1;
	}
	return 0;
}

int main(void) {

	uint16_t dig_T1;
	int16_t  dig_T2;
	int16_t  dig_T3;
	int32_t  adc_T;
	uint8_t  status;
	double   var1, var2;

	int fd = open("/dev/i2c-1", O_RDWR);
	if (fd == -1) {
		perror("open");
		exit(1);
	}

	int err = ioctl(fd, I2C_SLAVE, 0x76);
	if (err == -1) {
		perror("ioctl");
		exit(1);
	}

	// Read calibration
	uint8_t calib[6];
	if (read_regs(fd, 0x88, calib, 6) < 0) {
		exit(1);
	}
	dig_T1 = (uint16_t)((calib[1] << 8) | calib[0]);
	dig_T2 = (int16_t) ((calib[3] << 8) | calib[2]);
	dig_T3 = (int16_t) ((calib[5] << 8) | calib[4]);

	// Start measurement
	if (write_reg(fd, 0xF4, 0x21) < 0) {
		exit(1);
	}

	// Wait for it to finish 
	usleep(5000);
	do {
		if (read_regs(fd, 0xF3, &status, 1) < 0) {
			exit(1);
		}
	} while (status & 0x08);

	// Read the temperature
	uint8_t data[3];
	if (read_regs(fd, 0xFA, data, 3) < 0) {
		exit(1);
	}
	adc_T = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | (data[2] >> 4);

	// Compensation formula
	var1 = (adc_T/16384.0 - dig_T1/1024.0) * dig_T2;
	var2 = (adc_T/131072.0 - dig_T1/8192.0) * (adc_T/131072.0 - dig_T1/8192.0) * dig_T3;
	double temperature = (var1 + var2) / 5120.0;

	printf("Temperature: %.2f C\n", temperature);

	close(fd);

	return 0;
}