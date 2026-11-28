#ifndef HELLO_IOCTL_H
#define HELLO_IOCTL_H

#include <linux/ioctl.h>

struct hello_stats {
	int total_opens;
	int total_closes;
	int bytes_read;
	int bytes_written;
};

#define HELLO_STATS_GET   _IOR('h', 1, struct hello_stats)
#define HELLO_STATS_CLEAR _IO('h', 2)

#endif
