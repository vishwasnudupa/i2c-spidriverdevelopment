#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/timer.h>
#include <linux/completion.h>
#include <linux/slab.h>

#define ADAPTER_NAME "advanced_i2c_irq"

/* 
 * This driver demonstrates INTERRUPT-DRIVEN transactions.
 * Since we don't have real hardware, we use a Kernel Timer to simulate
 * the hardware "finishing" a byte transfer after a delay.
 */

struct my_i2c_dev {
    struct i2c_adapter adap;
    struct completion cmd_complete;
    struct timer_list sim_hw_timer;
    int error;
};

static struct my_i2c_dev *my_dev;

/* 
 * The "Interrupt Handler" 
 * In a real driver, this runs when the HW line goes high.
 * Here, it runs when the timer expires.
 */
static void sim_isr_callback(struct timer_list *t)
{
    struct my_i2c_dev *dev = from_timer(dev, t, sim_hw_timer);
    
    /* Hardware says: "Im done!" */
    /* printk(KERN_INFO "advanced_i2c: IRQ fired! Transfer done.\n"); */
    
    dev->error = 0; /* Assume success */
    
    /* Wake up the process waiting in master_xfer */
    complete(&dev->cmd_complete);
}

static int advanced_master_xfer(struct i2c_adapter *adap, struct i2c_msg *msgs, int num)
{
    struct my_i2c_dev *dev = i2c_get_adapdata(adap);
    int i;
    unsigned long time_left;
    
    for (i = 0; i < num; i++) {
        /* 
         * 1. Prepare for waiting 
         * We must reinit completion before every usage.
         */
        reinit_completion(&dev->cmd_complete);
        dev->error = -ETIMEDOUT; // Default to error if we timeout

        /* 
         * 2. "Kick" the Hardware 
         * In real life: writeb(VAL, REG_TX); writeb(START, REG_CTRL);
         * Here: Set a timer for 10ms to simulate bus speed.
         */
        /* printk(KERN_INFO "advanced_i2c: Starting msg %d (Len: %d). Sleeping...\n", i, msgs[i].len); */
        mod_timer(&dev->sim_hw_timer, jiffies + msecs_to_jiffies(10)); // 10ms simulation delay

        /* 
         * 3. Sleep and Wait for IRQ 
         * This puts the CPU to sleep (process state: TASK_INTERRUPTIBLE/UNINTERRUPTIBLE)
         * It will not burn CPU cycles while waiting.
         */
        time_left = wait_for_completion_timeout(&dev->cmd_complete, HZ); /* Wait max 1 sec */
        
        if (time_left == 0) {
            printk(KERN_ERR "advanced_i2c: Transaction Timed Out!\n");
            return -ETIMEDOUT;
        }
        
        /* Check if ISR reported other errors (NACK) */
        if (dev->error)
            return dev->error;
    }
    
    return num;
}

static u32 advanced_func(struct i2c_adapter *adap)
{
    return I2C_FUNC_I2C | I2C_FUNC_SMBUS_EMUL;
}

static const struct i2c_algorithm advanced_algo = {
    .master_xfer = advanced_master_xfer,
    .functionality = advanced_func,
};

static int __init advanced_init(void)
{
    int ret;
    
    my_dev = kzalloc(sizeof(*my_dev), GFP_KERNEL);
    if (!my_dev) return -ENOMEM;
    
    /* Init Timer (Simulated IRQ) */
    timer_setup(&my_dev->sim_hw_timer, sim_isr_callback, 0);
    
    /* Init Completion */
    init_completion(&my_dev->cmd_complete);
    
    /* Setup Adapter */
    my_dev->adap.owner = THIS_MODULE;
    my_dev->adap.class = I2C_CLASS_HWMON;
    my_dev->adap.algo = &advanced_algo;
    strscpy(my_dev->adap.name, ADAPTER_NAME, sizeof(my_dev->adap.name));
    
    i2c_set_adapdata(&my_dev->adap, my_dev);
    
    ret = i2c_add_adapter(&my_dev->adap);
    if (ret < 0) {
        kfree(my_dev);
        return ret;
    }
    
    printk(KERN_INFO "advanced_i2c: Loaded. Interrupt-driven simulation ready.\n");
    return 0;
}

static void __exit advanced_exit(void)
{
    del_timer_sync(&my_dev->sim_hw_timer); /* Ensure timer is gone */
    i2c_del_adapter(&my_dev->adap);
    kfree(my_dev);
    printk(KERN_INFO "advanced_i2c: Unloaded.\n");
}

module_init(advanced_init);
module_exit(advanced_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Driver Developer");
MODULE_DESCRIPTION("Module 5: Interrupt/Completion based I2C Driver");
