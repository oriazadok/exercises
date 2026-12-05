#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <i2c/smbus.h>


int main() {
	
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

	__s32 reg = i2c_smbus_read_byte_data(fd, 0xD0);
	if(reg == -1) {
		perror("i2c_smbus_read_byte_data");
		exit(1);
	}

	printf("0x%x\n", reg);
	
	close(fd);

	return 0;

}
