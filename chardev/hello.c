#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/atomic.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/minmax.h>

#include "hello_ioctl.h"

#define DEV_NAME "hello_dev"
#define CLASS_NAME "hello_class"
#define DEV_COUNT 1
#define BUF_SIZE 1024

struct hello_dev {
	struct cdev cdev;

	atomic_t total_opens;
	atomic_t total_closes;
	atomic_t bytes_read;
	atomic_t bytes_written;

	char data[BUF_SIZE];
	size_t size;
	struct mutex lock;
};

static dev_t hello_devt;
static struct class *hello_class;
static struct device *hello_device;
static struct hello_dev hello;


static int hello_open(struct inode *inode, struct file *filp) {
	struct hello_dev *dev = container_of(inode->i_cdev, struct hello_dev, cdev);

	filp->private_data = dev;

	atomic_inc(&dev->total_opens);

	// pr_info("hello: open, total_opens=%d\n", atomic_read(&dev->total_opens));

	return 0;
}

static int hello_release(struct inode *inode, struct file *filp) {

	struct hello_dev *dev = filp->private_data;

	atomic_inc(&dev->total_closes);

	// pr_info("hello: close, total_closes=%d\n", atomic_read(&dev->total_closes));
	return 0;
}

static ssize_t hello_read(struct file *filp, char __user *buff, size_t count, loff_t *offp) {

	struct hello_dev *dev = filp->private_data;
	size_t n;
 
	if (mutex_lock_interruptible(&dev->lock)) {
		return -ERESTARTSYS;
	}
 

	if (*offp >= dev->size) {
		mutex_unlock(&dev->lock);
		return 0;
	}
 
	n = min_t(size_t, count, dev->size - *offp);
 
	if (copy_to_user(buff, dev->data + *offp, n)) {
		mutex_unlock(&dev->lock);
		return -EFAULT;
	}
 
	*offp += n;
	mutex_unlock(&dev->lock);
	atomic_add(n, &dev->bytes_read);
 
	// pr_info("hello: read  %zu bytes, pos now %lld\n", n, *offp);
	return n;

}

static ssize_t hello_write(struct file *filp, const char __user *buff, size_t count, loff_t *offp) {

	struct hello_dev *dev = filp->private_data;
	size_t n;
 
	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;
 
	if (*offp >= BUF_SIZE) {
		mutex_unlock(&dev->lock);
		return -ENOSPC;
	}
 
	n = min_t(size_t, count, BUF_SIZE - *offp);
 
	if (copy_from_user(dev->data + *offp, buff, n)) {
		mutex_unlock(&dev->lock);
		return -EFAULT;
	}
 
	*offp += n;
	if (*offp > dev->size) {
		dev->size = *offp;
	}

	mutex_unlock(&dev->lock);
	atomic_add(n, &dev->bytes_written);
 
	// pr_info("hello: write %zu bytes, pos now %lld, size %zu\n", n, *offp, dev->size);

	return n;
}

static long hello_ioctl(struct file *filp, unsigned int cmd, unsigned long arg) {
	struct hello_dev *dev = filp->private_data;
	struct hello_stats st;

	switch (cmd) {
	case HELLO_STATS_GET:

		st.total_opens   = atomic_read(&dev->total_opens);
		st.total_closes  = atomic_read(&dev->total_closes);
		st.bytes_read    = atomic_read(&dev->bytes_read);
		st.bytes_written = atomic_read(&dev->bytes_written);

		/* arg = address of the user's struct hello_stats */
		if (copy_to_user((void __user *)arg, &st, sizeof(st)))
			return -EFAULT;
		return 0;

	case HELLO_STATS_CLEAR:
		atomic_set(&dev->total_opens, 0);
		atomic_set(&dev->total_closes, 0);
		atomic_set(&dev->bytes_read, 0);
		atomic_set(&dev->bytes_written, 0);
		return 0;

	default:
		return -ENOTTY;
	}
}

static const struct file_operations hello_fops = {
	.owner = THIS_MODULE,
	.open = hello_open,
	.release = hello_release,
	.read = hello_read,
	.write = hello_write,
	.llseek = default_llseek,
	.unlocked_ioctl = hello_ioctl,
};

static int __init hello_init(void) {

	int ret;

	mutex_init(&hello.lock);

	// Get a device number
	ret = alloc_chrdev_region(&hello_devt, 0, DEV_COUNT, DEV_NAME);
	if (ret < 0) {
		pr_err("alloc_chrdev_region failed: %d\n", ret);
		return ret;
	}

	// Link the number to our file_operations
	cdev_init(&hello.cdev, &hello_fops);
	hello.cdev.owner = THIS_MODULE;

	ret = cdev_add(&hello.cdev, hello_devt ,DEV_COUNT);
	if (ret < 0) {
		pr_err("cdev_add failed: %d\n", ret);
		unregister_chrdev_region(hello_devt, DEV_COUNT);
		return ret;
	}

	// Create the class
	hello_class = class_create(CLASS_NAME);
	if(IS_ERR(hello_class)) {
		cdev_del(&hello.cdev);
		unregister_chrdev_region(hello_devt, DEV_COUNT);
		return PTR_ERR(hello_class);
	}

	// Create the device
	hello_device = device_create(hello_class, NULL, hello_devt, NULL, DEV_NAME);
	if(IS_ERR(hello_device)) {
		class_destroy(hello_class);
		cdev_del(&hello.cdev);
		unregister_chrdev_region(hello_devt, DEV_COUNT);
		return PTR_ERR(hello_device);
	}

	pr_info("hello: /dev/%s created,  major=%d minor=%d\n", 
		DEV_NAME, MAJOR(hello_devt), MINOR(hello_devt));
	
	
	return 0;
}

static void __exit hello_exit(void) {
	device_destroy(hello_class, hello_devt);
	class_destroy(hello_class);
	cdev_del(&hello.cdev);
	unregister_chrdev_region(hello_devt, DEV_COUNT);
	pr_info("Bye bye world!\n");
}


MODULE_LICENSE("GPL");

module_init(hello_init);
module_exit(hello_exit);

