#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE "/dev/hello_dev"

int main(int argc, char *argv[]) {
	const char *text;
	off_t offset = 0;
	ssize_t n;
	int fd;

	if (argc < 2) {
		fprintf(stderr, "usage: %s \"text\" [offset]\n", argv[0]);
		return 1;
	}
	text = argv[1];
	if (argc > 2) {
		offset = atol(argv[2]);
	}

	fd = open(DEVICE, O_WRONLY);
	if (fd < 0) {
		perror("open " DEVICE);
		return 1;
	}

	if (offset > 0 && lseek(fd, offset, SEEK_SET) < 0) {
		perror("lseek");
		close(fd);
		return 1;
	}

	n = write(fd, text, strlen(text));
	if (n < 0) {
		perror("write");
		close(fd);
		return 1;
	}
	printf("wrote %zd bytes at offset %ld\n", n, (long)offset);

	close(fd);
	return 0;
}
