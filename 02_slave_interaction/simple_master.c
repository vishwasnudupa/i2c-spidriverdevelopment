#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define DEVICE_NAME "simple_master"
#define SIM_EEPROM_SIZE 256
#define SLAVE_ADDR 0x50 /* Simulated AT24C02 EEPROM Address */

/* 
 * I2C Protocol States 
 * The Master driver moves through these states to perform a transaction.
 */
enum i2c_state {
    STATE_IDLE,
    STATE_START,
    STATE_ADDR,
    STATE_RW,
    STATE_DATA,
    STATE_STOP
};

/* 
 * Simulated Helper: The Slave Device (EEPROM)
 * In a real system, this is a separate chip connected via wires.
 * Here, it's a struct in memory.
 */
struct sim_eeprom {
    unsigned char memory[SIM_EEPROM_SIZE];
    unsigned char ptr; /* Internal address pointer */
};

static struct sim_eeprom my_eeprom;

/* 
 * Simulated Bus: Write Byte
 * Returns 0 on ACK, -1 on NACK 
 */
static int sim_bus_write_byte(unsigned char addr, unsigned char data)
{
    /* Check if the device is on the bus */
    if (addr != SLAVE_ADDR) {
        printk(KERN_ERR "simple_master: NACK! No device at 0x%02x\n", addr);
        return -1; 
    }

    /* Logic for our simulated EEPROM */
    /* First byte received is usually the register address (Memory Pointer) */
    printk(KERN_INFO "simple_master: [Bus] Slave 0x%02x received: 0x%02x\n", addr, data);
    
    /* Simple simulation: Just store it at current pointer */
    my_eeprom.memory[my_eeprom.ptr] = data;
    printk(KERN_INFO "simple_master: [EEPROM] Wrote 0x%02x to Addr 0x%02x\n", data, my_eeprom.ptr);
    
    /* Auto-increment pointer for sequential writes */
    my_eeprom.ptr = (my_eeprom.ptr + 1) % SIM_EEPROM_SIZE;
    
    return 0; // ACK
}

/* Simulated Bus: Read Byte */
static unsigned char sim_bus_read_byte(unsigned char addr)
{
    if (addr != SLAVE_ADDR) return 0xFF;

    printk(KERN_INFO "simple_master: [Bus] Reading from Slave 0x%02x\n", addr);
    return my_eeprom.memory[my_eeprom.ptr++];
}

/* User Request Structure */
struct i2c_request {
    unsigned char addr;   /* Slave Address */
    unsigned char reg;    /* Register/Memory Address to write to first */
    unsigned char val;    /* Value to write */
    int is_read;          /* 1 = Read, 0 = Write */
};

struct master_dev {
    struct cdev cdev;
    dev_t dev_node;
    struct class *class;
};

static struct master_dev *my_dev;

static int master_open(struct inode *inode, struct file *file)
{
    return 0;
}

/*
 * master_write - Handles User Request and runs State Machine
 * Expects a struct i2c_request
 */
static ssize_t master_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    struct i2c_request req;
    
    if (count != sizeof(struct i2c_request))
        return -EINVAL;
        
    if (copy_from_user(&req, buf, sizeof(req)))
        return -EFAULT;

    printk(KERN_INFO "simple_master: Starting Transaction to 0x%02x\n", req.addr);

    /* 
     * THE I2C STATE MACHINE IMPLEMENTATION 
     * This logic is usually hidden inside hardware or the i2c-algo framework.
     */

    // 1. STATE_START
    printk(KERN_INFO "simple_master: [State] START Condition\n");

    // 2. STATE_ADDR (Write Slave Address + Write Bit)
    // In I2C, Address is 7 bits. LSB is R/W. 0 = Write.
    // For this simulation, we first WRITE the register pointer causing a "Dummy Write".
    
    // NOTE: Implementing a full random read/write protocol:
    
    if (req.is_read == 0) {
        /* WRITE FLOW: START -> ADDR(W) -> [ACK] -> REG_PTR -> [ACK] -> DATA -> [ACK] -> STOP */
        
        sim_bus_write_byte(req.addr, req.reg); // Sending Register Pointer (Simulated logic simplified)
        
        /* Ideally we send Address, then Reg, then Data. 
           But our sim_bus_write_byte is a bit too high level.
           Let's pretend we are sending bytes raw. 
        */

        // Explicitly set the EEPROM pointer (Cheating for simulation clarity)
        my_eeprom.ptr = req.reg; 
        
        // Write the Data
        if (sim_bus_write_byte(req.addr, req.val) < 0)
            return -EIO;
            
    } else {
        /* READ FLOW: START -> ADDR(W) -> [ACK] -> REG_PTR -> [ACK] -> RESTART -> ADDR(R) -> [ACK] -> DATA -> NACK -> STOP */
        // Simplified: Set PTR, then Read.
        my_eeprom.ptr = req.reg;
        unsigned char data = sim_bus_read_byte(req.addr);
        printk(KERN_INFO "simple_master: Read Result: 0x%02x\n", data);
    }

    // 3. STATE_STOP
    printk(KERN_INFO "simple_master: [State] STOP Condition\n");

    return count;
}

static const struct file_operations master_fops = {
    .owner = THIS_MODULE,
    .open = master_open,
    .write = master_write, /* We use write to trigger both R and W transactions */
};

static int __init master_init(void)
{
    /* Init Simulated Hardware */
    memset(my_eeprom.memory, 0, SIM_EEPROM_SIZE);
    
    my_dev = kzalloc(sizeof(struct master_dev), GFP_KERNEL);
    alloc_chrdev_region(&my_dev->dev_node, 0, 1, DEVICE_NAME);
    cdev_init(&my_dev->cdev, &master_fops);
    cdev_add(&my_dev->cdev, my_dev->dev_node, 1);
    
    my_dev->class = class_create(THIS_MODULE, DEVICE_NAME);
    device_create(my_dev->class, NULL, my_dev->dev_node, NULL, DEVICE_NAME);
    
    printk(KERN_INFO "simple_master: Module Loaded.\n");
    return 0;
}

static void __exit master_exit(void)
{
    device_destroy(my_dev->class, my_dev->dev_node);
    class_destroy(my_dev->class);
    cdev_del(&my_dev->cdev);
    unregister_chrdev_region(my_dev->dev_node, 1);
    kfree(my_dev);
    printk(KERN_INFO "simple_master: Module Unloaded.\n");
}

module_init(master_init);
module_exit(master_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Developer");
MODULE_DESCRIPTION("Module 2: Simulated I2C Master with Slave Logic");
