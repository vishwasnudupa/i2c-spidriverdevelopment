#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/mod_devicetable.h>
#include <linux/io.h>
#include <linux/slab.h>

/*
 * This driver demonstrates the "Platform Driver" model.
 * It doesn't hardcode addresses. Instead, it asks the Kernel:
 * "Give me the resources for the device matched by 'test,my-i2c-ctrl'"
 */

#define DRIVER_NAME "my_platform_i2c"

struct my_i2c_dev {
    struct platform_device *pdev;
    void __iomem *base_addr; /* Virtual Address of mapped registers */
    int irq;
    /* Add simulation state here if needed */
};

/*
 * my_i2c_probe - Called when a matching device is found
 * 1. Get Resources (Memory, IRQ) from Device Tree
 * 2. Remap Memory (ioremap)
 * 3. Initialize Hardware
 */
static int my_i2c_probe(struct platform_device *pdev)
{
    struct my_i2c_dev *dev;
    struct resource *res;
    
    printk(KERN_INFO "my_platform_i2c: Probe called for %s\n", dev_name(&pdev->dev));

    dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
    if (!dev) return -ENOMEM;
    
    dev->pdev = pdev;
    platform_set_drvdata(pdev, dev);

    /* 1. Get Memory Resource from DT */
    /* equivalent to: reg = <0x12340000 0x100>; */
    res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (!res) {
        printk(KERN_ERR "my_platform_i2c: No memory resource\n");
        return -ENODEV;
    }
    printk(KERN_INFO "my_platform_i2c: Resource Start: 0x%llx, End: 0x%llx\n", 
            (unsigned long long)res->start, (unsigned long long)res->end);

    /* 2. Remap Memory (Simulated or Real) */
    /* 
     * devm_ioremap_resource handles requesting the region and remapping it.
     * Note: On a PC without this physical address, this might fail or return a dummy.
     * For simulation, we often just skip using the pointer if we know it's fake.
     */
    dev->base_addr = devm_ioremap_resource(&pdev->dev, res);
    if (IS_ERR(dev->base_addr)) {
        printk(KERN_ERR "my_platform_i2c: Failed to map memory\n");
        return PTR_ERR(dev->base_addr);
    }
    
    printk(KERN_INFO "my_platform_i2c: Memory mapped at 0x%p\n", dev->base_addr);

    /* 3. Get IRQ (Optional) */
    dev->irq = platform_get_irq(pdev, 0);
    if (dev->irq < 0)
        printk(KERN_INFO "my_platform_i2c: No IRQ defined (Polling mode)\n");
    else
        printk(KERN_INFO "my_platform_i2c: IRQ Number: %d\n", dev->irq);

    printk(KERN_INFO "my_platform_i2c: Probe Successful!\n");
    return 0;
}

static int my_i2c_remove(struct platform_device *pdev)
{
    struct my_i2c_dev *dev = platform_get_drvdata(pdev);
    printk(KERN_INFO "my_platform_i2c: Remove called for %s\n", dev_name(&pdev->dev));
    
    /* devm_ handles iounmap and kfree automatically! */
    return 0;
}

/* 
 * Device Tree Matching Table 
 * This string MUST match the 'compatible' property in the .dts file.
 */
static const struct of_device_id my_i2c_of_match[] = {
    { .compatible = "test,my-i2c-ctrl", },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, my_i2c_of_match);

static struct platform_driver my_i2c_driver = {
    .probe = my_i2c_probe,
    .remove = my_i2c_remove,
    .driver = {
        .name = DRIVER_NAME,
        .of_match_table = my_i2c_of_match,
        .owner = THIS_MODULE,
    },
};

/* Using module_platform_driver() helper macro replaces init/exit boilerplate */
module_platform_driver(my_i2c_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Developer");
MODULE_DESCRIPTION("Module 3: Platform Driver demonstration");
