#include <linux/module.h>
#include <linux/platform_device.h>

/*
 * This module purely exists to CREATE the device that the other driver expects.
 * In a real embedded system, the Bootloader passes the Device Tree to the kernel,
 * and the kernel creates these devices automatically.
 * On a PC/WSL, we can manually create it to trigger the 'probe'.
 */

#define BUS_IO_ADDR_BASE 0x10000000 /* Arbitrary fake physical address */
#define BUS_IO_SIZE      0x100

static struct resource my_resources[] = {
    {
        .start = BUS_IO_ADDR_BASE,
        .end   = BUS_IO_ADDR_BASE + BUS_IO_SIZE - 1,
        .flags = IORESOURCE_MEM,
    },
    /* We could add an IRQ resource here too */
};

static void my_dev_release(struct device *dev)
{
    /* Nothing to do here */
}

static struct platform_device my_pdev = {
    .name = "my_platform_i2c", /* Must match driver->driver.name if not using DT */
    .id = -1,
    .num_resources = ARRAY_SIZE(my_resources),
    .resource = my_resources,
    .dev = {
        .release = my_dev_release,
        /* 
         * To match via Device Tree (Simulation):
         * We would need to attach an of_node, which is complex manually.
         * For this exercise, we often rely on name matching for manual creation,
         * BUT the driver uses 'test,my-i2c-ctrl'.
         * 
         * Trick: Linux allows "Driver Name" mapping if DT is missing.
         * Our driver name is "my_platform_i2c".
         */
    }
};

static int __init pseudo_device_init(void)
{
    printk(KERN_INFO "pseudo_device: Registering platform device...\n");
    return platform_device_register(&my_pdev);
}

static void __exit pseudo_device_exit(void)
{
    platform_device_unregister(&my_pdev);
    printk(KERN_INFO "pseudo_device: Device Unregistered.\n");
}

module_init(pseudo_device_init);
module_exit(pseudo_device_exit);
MODULE_LICENSE("GPL");
