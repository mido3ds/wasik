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

struct proc_dir_entry *wasik_dir, *wasik_run_file;

static ssize_t write_proc(struct file *filp, const char *user_buf, size_t count, loff_t *offp)
{
    char *buf;
    int ret = 0;

    if (count >= BUFFER_SIZE) {
        ret = -EINVAL;
        goto out;
    }

    if ((buf = kzalloc(count+1, GFP_KERNEL)) == NULL) {
        ret = -ENOMEM;
        goto out;
    }

    if (copy_from_user(buf, user_buf, count)) {
        ret = -EINVAL;
        goto out_mem;
    }

    pr_info("[write_proc] I should execute: %s\n", buf);

    pr_info("[write_proc] I will sleep for 5 seconds to simulate executing\n");
    set_current_state(TASK_INTERRUPTIBLE);
	schedule_timeout(5 * HZ);

out_mem:
    kfree(buf);
out:
    return ret;
}

static struct file_operations proc_fops = {
    write: write_proc,
};

static int __init wasik_init(void)
{
    int ret;

    if ((wasik_dir = proc_mkdir(WASIK_DIR_NAME, NULL)) == NULL) {
        pr_err("[wasik_init]: proc_mkdir failed\n");
        ret = -EINVAL;
        goto out;
    }

    if ((wasik_run_file = proc_create(WASIK_RUN_FILE, 0, wasik_dir, &proc_fops)) == NULL) {
        pr_err("[wasik_init]: proc_create failed\n");
        ret = -EINVAL;
        goto out_dir;
    }

    return 0;

out_dir:
    proc_remove(wasik_dir);
out:
    return ret;
}

static void __exit wasik_exit(void)
{
    proc_remove(wasik_run_file);
    proc_remove(wasik_dir);
}

module_init(wasik_init);
module_exit(wasik_exit);
