#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>
#include <linux/of.h>

static const struct of_device_id hello_dt_ids[] = {
	{ .compatible = "hello-node" },
	{ }
};

static void hello_print(struct platform_device *pdev, const char *where) {
	struct device_node *np = pdev->dev.of_node;
	u32 addr = 0, size = 0;
	bool enabled;

	of_property_read_u32(np, "#address-cells", &addr);
	of_property_read_u32(np, "#size-cells", &size);
	enabled = of_property_read_bool(np, "hello,enabled");

	pr_info("%s: #address-cells=%u #size-cells=%u hello,enabled=%s\n",
		where, addr, size, enabled ? "true" : "false");
}

static int hello_probe(struct platform_device *pdev) {
	hello_print(pdev, "probe");
	return 0;
}

static void hello_remove(struct platform_device *pdev) {
	hello_print(pdev, "remove");
}

static struct platform_driver dt_driver = {
	.probe  = hello_probe,
	.remove = hello_remove,
	.driver = {
		.name = "hello",
		.of_match_table = hello_dt_ids,
	},
};

module_platform_driver(dt_driver);
MODULE_LICENSE("GPL");
