#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <i2c/smbus.h>


int main() {
	
	int fd = open("/dev/i2c-1", O_RDWR);
	ioctl(fd, I2C_SLAVE, 0x76);
	__s32 reg = i2c_smbus_read_byte_data(fd, 0xD0);
	printf("0x%x\n", reg);
	
	close(fd);

	return 0;

}
