#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <asm/io.h>
#include <linux/uaccess.h>
#include <linux/ioport.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/slab.h>

#include "../wasik-api.h"

MODULE_DESCRIPTION("WASIK");
MODULE_AUTHOR("M.Adas, Ahmed.M, Yousry.M, Abdulrahman.K");
MODULE_LICENSE("GPLv3");

static char *buf;

static ssize_t write_proc(struct file *filp, const char *user_buf, size_t count, loff_t *offp)
{
    unsigned long actual_len = min(count, (size_t) BUFFER_SIZE-1);

    memset(buf, 0, BUFFER_SIZE);
    copy_from_user(buf, user_buf, actual_len);

    pr_info("I should execute: %s\n", buf);

    pr_info("I will sleep for 5 seconds to simulate executing\n");
    set_current_state(TASK_INTERRUPTIBLE);
	schedule_timeout(5 * HZ);

    return 0;
}

static struct file_operations proc_fops = {
    write: write_proc,
};

static int __init wasik_init(void)
{
    if ((buf = kmalloc(BUFFER_SIZE, GFP_KERNEL)) == NULL) {
        return -ENOMEM;
    }
    
    if (proc_create(WASIK_RUN_FILE, 0, NULL, &proc_fops) == NULL) {
        kfree(buf);
        return -EINVAL;
    }

    return 0;
}

static void __exit wasik_exit(void)
{
    remove_proc_entry(WASIK_RUN_FILE, NULL);
    kfree(buf);
}

module_init(wasik_init);
module_exit(wasik_exit);
