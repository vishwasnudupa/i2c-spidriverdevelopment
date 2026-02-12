#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/slab.h>

/*
 * This generic driver implements a "Virtual I2C Adapter".
 * It registers with the I2C Subsystem.
 * When you use 'i2cdetect' or a client driver, the kernel calls OUR 'master_xfer' function.
 */

#define ADAPTER_NAME "my_virtual_i2c_adapter"

/* Simulated "Hardware" Slave (EEPROM at 0x50) */
static unsigned char sim_eeprom[256];
static int eeprom_ptr = 0;

/*
 * sim_i2c_xfer_msg - Handle a single I2C Message
 * This mimics the hardware controller sending bytes on the wire.
 */
static int sim_i2c_xfer_msg(struct i2c_adapter *adap, struct i2c_msg *msg)
{
    int i;
    
    if (msg->addr != 0x50) {
        /* Simulate NACK for any other address */
        return -ENXIO;
    }

    if (msg->flags & I2C_M_RD) {
        /* READ Transaction */
        /* printk(KERN_INFO "my_adapter: Reading %d bytes from 0x%02x\n", msg->len, msg->addr); */
        for (i = 0; i < msg->len; i++) {
            msg->buf[i] = sim_eeprom[eeprom_ptr++];
            eeprom_ptr %= 256;
        }
    } else {
        /* WRITE Transaction */
        /* printk(KERN_INFO "my_adapter: Writing %d bytes to 0x%02x\n", msg->len, msg->addr); */
        for (i = 0; i < msg->len; i++) {
            /* 
             * Protocol assumption for AT24C02:
             * The first byte of a write is usually the Address Pointer.
             * But generic I2C doesn't know that. It just sends bytes.
             * For this simulation, let's say the FIRST byte of the FIRST write msg is the pointer.
             * But that's hard to track across messages.
             * Simplified: Just write to memory at current pointer, 
             * unless we implement a robust state machine.
             * 
             * Better Simulation Loop:
             * On real I2C EEPROM:
             *  Master Start -> Addr(W) -> [ACK] -> Pointer(0x10) -> [ACK] -> Data(0xAA) -> Stop
             * This comes as ONE message of length 2.
             * Byte 0 = Pointer
             * Byte 1 = Data
             */
             
            /* Hacky simulation: If len is 1, assume it's setting pointer. If len > 1, assume data write. */
            if (msg->len == 1) {
                eeprom_ptr = msg->buf[i];
            } else {
                if (i == 0) eeprom_ptr = msg->buf[i]; /* First byte is addr */
                else {
                    sim_eeprom[eeprom_ptr++] = msg->buf[i]; /* Subsequent are data */
                    eeprom_ptr %= 256;
                }
            }
        }
    }
    return 0;
}

/*
 * master_xfer - Main entry point from I2C Core
 * Receives an array of messages representing a transaction.
 */
static int my_i2c_master_xfer(struct i2c_adapter *adap, struct i2c_msg *msgs, int num)
{
    int i, ret;
    
    /* Simulate Bus Activity */
    for (i = 0; i < num; i++) {
        ret = sim_i2c_xfer_msg(adap, &msgs[i]);
        if (ret < 0)
            return ret; /* NACK or Error, stop transaction */
    }
    
    /* Return number of messages processed successfully */
    return num;
}

/* 
 * functionality - Tells the core what we support (I2C, SMBUS, 10-bit addr, etc.) 
 */
static u32 my_i2c_func(struct i2c_adapter *adap)
{
    return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static const struct i2c_algorithm my_i2c_algo = {
    .master_xfer = my_i2c_master_xfer,
    .functionality = my_i2c_func,
};

static struct i2c_adapter my_adapter = {
    .owner = THIS_MODULE,
    .class = I2C_CLASS_HWMON | I2C_CLASS_SPD,
    .algo = &my_i2c_algo,
    .name = ADAPTER_NAME,
};

static int __init my_adapter_init(void)
{
    int ret;
    
    /* Reset Simulation Memory */
    memset(sim_eeprom, 0, 256);
    
    /* Register the adapter */
    /* This will assign a bus number automatically (e.g., i2c-0, i2c-1) */
    ret = i2c_add_adapter(&my_adapter);
    if (ret < 0)
        return ret;
        
    printk(KERN_INFO "my_adapter: Registered Virtual I2C Adapter\n");
    return 0;
}

static void __exit my_adapter_exit(void)
{
    i2c_del_adapter(&my_adapter);
    printk(KERN_INFO "my_adapter: Unregistered Adapter\n");
}

module_init(my_adapter_init);
module_exit(my_adapter_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Developer");
MODULE_DESCRIPTION("Module 4: Virtual I2C Adapter Driver");
