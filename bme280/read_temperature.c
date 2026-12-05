#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <i2c/smbus.h>


int main() {

	int temperature = 0;
	
	int fd = open("/dev/i2c-1", O_RDONLY);
	if(fd == -1) {
		perror("open");
		exit(1);
	}

	int err = ioctl(fd, I2C_SLAVE, 0x76);
	if(err == -1) {
		perror("ioctl");
		exit(1);
	}

	__s32 reg_fa = i2c_smbus_read_byte_data(fd, 0xFA);
	if(reg_fa == -1) {
		perror("i2c_smbus_read_byte_data");
		exit(1);
	}
	
	__s32 reg_fb = i2c_smbus_read_byte_data(fd, 0xFB);
	if(reg_fb == -1) {
		perror("i2c_smbus_read_byte_data");
		exit(1);
	}

	__s32 reg_fc = i2c_smbus_read_byte_data(fd, 0xFC);
	if(reg_fc == -1) {
		perror("i2c_smbus_read_byte_data");
		exit(1);
	}

	temperature = reg_fa;
	temperature = temperature << 8;

	temperature += reg_fb;
	temperature = temperature << 4;

	reg_fc = reg_fc >> 4;
	temperature += reg_fc;

	printf("temperature is: %d\n", temperature);
	
	close(fd);

	return 0;

}
