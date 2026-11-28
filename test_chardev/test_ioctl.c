#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "hello_ioctl.h"

static void print_stats(int fd) {
	struct hello_stats st;

	if (ioctl(fd, HELLO_STATS_GET, &st) < 0) {
		perror("ioctl HELLO_STATS_GET");
		return;
	}
	printf("total_opens=%d total_closes=%d bytes_read=%d bytes_written=%d\n",
	       st.total_opens, st.total_closes, st.bytes_read, st.bytes_written);
}

int main(void) {
	int fd = open("/dev/hello_dev", O_RDWR);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	printf("before: ");
	print_stats(fd);

	if (ioctl(fd, HELLO_STATS_CLEAR, 0) < 0) {
		perror("ioctl HELLO_STATS_CLEAR");
	}

	printf("after:  ");
	print_stats(fd);

	close(fd);
	return 0;
}
