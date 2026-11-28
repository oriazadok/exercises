/*
 * test_hello.c - user-space test for /dev/hello_dev (open / close)
 *
 * Usage:  ./test_hello [seconds]
 *   opens the device, keeps it open for <seconds> (default 0), closes it.
 *
 * Run two at once to see open_now=2 in dmesg:
 *   ./test_hello 5 &
 *   ./test_hello 1
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE "/dev/hello_dev"

int main(int argc, char *argv[])
{
	int secs = (argc > 1) ? atoi(argv[1]) : 0;
	int fd;

	fd = open(DEVICE, O_RDWR);          /* -> hello_open() in the driver */
	if (fd < 0) {
		perror("open " DEVICE);
		return 1;
	}
	printf("[pid %d] opened %s, fd=%d\n", getpid(), DEVICE, fd);

	if (secs > 0) {
		printf("[pid %d] keeping it open for %d s...\n", getpid(), secs);
		sleep(secs);
	}

	if (close(fd) < 0) {                /* -> hello_release() in the driver */
		perror("close");
		return 1;
	}
	printf("[pid %d] closed\n", getpid());
	return 0;
}
