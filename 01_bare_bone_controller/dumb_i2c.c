#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/slab.h>

#define DEVICE_NAME "dumb_i2c"
#define DUMB_I2C_MEM_SIZE 256

/* Simulated Hardware Registers */
#define REG_CTRL  0x00 /* Control Register */
#define REG_STATUS 0x04 /* Status Register */
#define REG_TX    0x08 /* Transmit Data Register */
#define REG_RX    0x0C /* Receive Data Register */
#define REG_CLK   0x10 /* Clock Divider Register */

/* Control Register Bits */
#define CTRL_ENABLE (1 << 0)
#define CTRL_START  (1 << 1)
#define CTRL_STOP   (1 << 2)

/* Status Register Bits */
#define STATUS_BUSY (1 << 0)
#define STATUS_ACK  (1 << 1)

struct dumb_i2c_dev {
    struct cdev cdev;
    dev_t dev_node;
    struct class *class;
    
    /* Simulated "Hardware" Memory */
    unsigned char registers[DUMB_I2C_MEM_SIZE];
    bool is_busy;
};

static struct dumb_i2c_dev *my_dev;

/* 
 * emulate_hardware_behavior - Simulates the hardware logic 
 * 
 * In a real driver, writing to a register would trigger a hardware state machine.
 * Here, we simulate that behavior. For example, setting the START bit in 
 * CTRL register might clear the STOP bit and set the BUSY bit.
 */
static void emulate_hardware_behavior(struct dumb_i2c_dev *dev, int reg_offset, unsigned char val)
{
    if (reg_offset == REG_CTRL) {
        if (val & CTRL_START) {
            printk(KERN_INFO "dumb_i2c: Hardware START condition detected.\n");
            dev->registers[REG_STATUS] |= STATUS_BUSY;
            /* Simulate data transmission delay */
        }
        if (val & CTRL_STOP) {
            printk(KERN_INFO "dumb_i2c: Hardware STOP condition detected.\n");
            dev->registers[REG_STATUS] &= ~STATUS_BUSY;
        }
    }
    
    if (reg_offset == REG_TX) {
        printk(KERN_INFO "dumb_i2c: Transmitting byte: 0x%02x\n", val);
        /* 
         * In real HW, this would shift bits out onto SDA.
         * We'll just simulate a successful ACK.
         */
        dev->registers[REG_STATUS] |= STATUS_ACK; 
    }
}

static int dumb_i2c_open(struct inode *inode, struct file *file)
{
    struct dumb_i2c_dev *dev = container_of(inode->i_cdev, struct dumb_i2c_dev, cdev);
    file->private_data = dev;
    return 0;
}

static int dumb_i2c_release(struct inode *inode, struct file *file)
{
    return 0;
}

/*
 * dumb_i2c_read - Read from our simulated registers
 * Usage: Userspace reads 1 byte to read the register at the current file position (offset).
 */
static ssize_t dumb_i2c_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    struct dumb_i2c_dev *dev = file->private_data;
    unsigned char val;
    
    if (*ppos >= DUMB_I2C_MEM_SIZE)
        return 0;
        
    if (count > DUMB_I2C_MEM_SIZE - *ppos)
        count = DUMB_I2C_MEM_SIZE - *ppos;

    /* Read from our "hardware" registers */
    val = dev->registers[*ppos];
    
    if (copy_to_user(buf, &val, 1))
        return -EFAULT;
        
    *ppos += 1;
    return 1;
}

/*
 * dumb_i2c_write - Write to our simulated registers
 * Usage: Userspace writes [Register Offset, Value] (2 bytes)
 * OR simplified: Write 1 byte to the current file position.
 * Let's implement: Pwrite style. Userspace lseeks to register, then writes value.
 */
static ssize_t dumb_i2c_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    struct dumb_i2c_dev *dev = file->private_data;
    unsigned char val;

    if (*ppos >= DUMB_I2C_MEM_SIZE)
        return -ENOSPC;

    if (copy_from_user(&val, buf, 1))
        return -EFAULT;

    /* Write to our "hardware" */
    dev->registers[*ppos] = val;
    
    /* Trigger the simulation logic */
    emulate_hardware_behavior(dev, *ppos, val);

    *ppos += 1;
    return 1;
}

static const struct file_operations dumb_i2c_fops = {
    .owner = THIS_MODULE,
    .open = dumb_i2c_open,
    .release = dumb_i2c_release,
    .read = dumb_i2c_read,
    .write = dumb_i2c_write,
    .llseek = default_llseek,
};

static int __init dumb_i2c_init(void)
{
    int ret;
    
    my_dev = kzalloc(sizeof(struct dumb_i2c_dev), GFP_KERNEL);
    if (!my_dev) return -ENOMEM;

    /* 1. Allocate Major/Minor numbers dynamically */
    ret = alloc_chrdev_region(&my_dev->dev_node, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ERR "dumb_i2c: Failed to allocate char dev region\n");
        goto err_free;
    }

    /* 2. Initialize cdev structure */
    cdev_init(&my_dev->cdev, &dumb_i2c_fops);
    my_dev->cdev.owner = THIS_MODULE;

    /* 3. Register with kernel */
    ret = cdev_add(&my_dev->cdev, my_dev->dev_node, 1);
    if (ret < 0) {
        printk(KERN_ERR "dumb_i2c: Failed to add cdev\n");
        goto err_unregister;
    }

    /* 4. Create Class and Device (udev rule creation) */
    my_dev->class = class_create(THIS_MODULE, DEVICE_NAME);
    if (IS_ERR(my_dev->class)) {
        ret = PTR_ERR(my_dev->class);
        goto err_del_cdev;
    }

    device_create(my_dev->class, NULL, my_dev->dev_node, NULL, DEVICE_NAME);

    printk(KERN_INFO "dumb_i2c: Init success. Device: /dev/%s\n", DEVICE_NAME);
    return 0;

err_del_cdev:
    cdev_del(&my_dev->cdev);
err_unregister:
    unregister_chrdev_region(my_dev->dev_node, 1);
err_free:
    kfree(my_dev);
    return ret;
}

static void __exit dumb_i2c_exit(void)
{
    device_destroy(my_dev->class, my_dev->dev_node);
    class_destroy(my_dev->class);
    cdev_del(&my_dev->cdev);
    unregister_chrdev_region(my_dev->dev_node, 1);
    kfree(my_dev);
    printk(KERN_INFO "dumb_i2c: Exit success\n");
}

module_init(dumb_i2c_init);
module_exit(dumb_i2c_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Developer");
MODULE_DESCRIPTION("A bare-bone simulated I2C controller driver");
