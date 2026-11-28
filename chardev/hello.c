#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/atomic.h>

#define DEV_NAME "hello_dev"
#define CLASS_NAME "hello_class"
#define DEV_COUNT 1

struct hello_dev {
	struct cdev cdev;
	atomic_t open_now;
	atomic_t total_opens;
	atomic_t total_closes;
};

static dev_t hello_devt;
static struct class *hello_class;
static struct device *hello_device;
static struct hello_dev hello;


static int hello_open(struct inode *inode, struct file *filp) {
	struct hello_dev *dev = container_of(inode->i_cdev, struct hello_dev, cdev);

	filp->private_data = dev;

	atomic_inc(&dev->open_now);
	atomic_inc(&dev->total_opens);

	pr_info("hello: open , open_now=%d total_opens=%d\n", 
		atomic_read(&dev->open_now), atomic_read(&dev->total_opens));

	return 0;
}

static int hello_release(struct inode *inode, struct file *filp) {

	struct hello_dev *dev = filp->private_data;

	atomic_dec(&dev->open_now);
	atomic_inc(&dev->total_closes);

	pr_info("hello: close , open_now=%d total_closes=%d\n", 
		atomic_read(&dev->open_now), atomic_read(&dev->total_closes));
	return 0;
}

static const struct file_operations hello_fops = {
	.owner = THIS_MODULE,
	.open = hello_open,
	.release = hello_release,
};

static int __init hello_init(void) {

	int ret;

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

