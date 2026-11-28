#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE "/dev/hello_dev"

int main(int argc, char *argv[]) {
	off_t offset = (argc > 1) ? atol(argv[1]) : 0;
	size_t chunk = (argc > 2) ? (size_t)atol(argv[2]) : 64;
	char buf[1024];
	ssize_t n;
	size_t total = 0;
	int fd;

	if (chunk == 0 || chunk > sizeof(buf)) {
		chunk = sizeof(buf);
	}

	fd = open(DEVICE, O_RDONLY);
	if (fd < 0) {
		perror("open " DEVICE);
		return 1;
	}

	if (offset > 0 && lseek(fd, offset, SEEK_SET) < 0) {
		perror("lseek");
		close(fd);
		return 1;
	}

	/* read in a loop until read() returns 0 (end of data) */
	while ((n = read(fd, buf, chunk)) > 0) {
		printf("read %zd bytes: \"%.*s\"\n", n, (int)n, buf);
		total += n;
	}
	
	if (n < 0) {
		perror("read");
		close(fd);
		return 1;
	}

	printf("end of data, %zu bytes total from offset %ld\n", total, (long)offset);
	close(fd);
	return 0;
}
