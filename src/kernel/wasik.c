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

static inline unsigned int _buf_get_argc(const char *buf) 
{
    unsigned int num = 0;
    size_t i = 0;
    for (i = 0; buf[i] != '\0'; i++) {
        if (buf[i] == '\r') {
            num++;
        }
    }
    return num;
}

static int buf_get_args(char *buf, int *argc, char **abs_path, char ***argv)
{
    unsigned int i;

    *argc = _buf_get_argc(buf)-1;
    pr_info("argc=%d\n", *argc);
    if (*argc <= 0) {
        return -EINVAL;
    }

    *abs_path = strsep(&buf, "\r");

    *argv = kmalloc_array(*argc, sizeof(char*), GFP_KERNEL);
    if (*argv == NULL) {
        return -ENOMEM;
    }

    for (i = 0; i < *argc; i++) {
        (*argv)[i] = strsep(&buf, "\r");
    }

    return 0;
}

static int wasm_execute(const char *abs_path, int argc, char **argv)
{
    int i;

    pr_info("[write_proc] Absolute path: %s\n", abs_path);

    for (i = 0; i < argc; i++) {
        pr_info("[write_proc] arg[%d]=%s\n", i, argv[i]);
    }

    pr_info("[write_proc] I will sleep for 5 seconds to simulate executing\n");
    set_current_state(TASK_INTERRUPTIBLE);
	schedule_timeout(5 * HZ);

    return 0;
}

static ssize_t write_proc(struct file *filp, const char *user_buf, size_t count, loff_t *offp)
{
    char *buf, *abs_path, **argv;
    int argc;
    int *exit_code = (int*) filp->private_data;

    // allocate more than count to avoid getting out of buffer 
    // bounds when parsing arguments in buf_get_argv
    if ((buf = kzalloc(count+1, GFP_KERNEL)) == NULL) {
        *exit_code = -ENOMEM;
        goto out;
    }

    if (copy_from_user(buf, user_buf, count)) {
        *exit_code = -EINVAL;
        goto out_mem;
    }

    if ((*exit_code = buf_get_args(buf, &argc, &abs_path, &argv))) {
        goto out_mem;
    }

    *exit_code = wasm_execute(abs_path, argc, argv);

    kfree(argv);
out_mem:
    kfree(buf);
out:
    return count;
}

static ssize_t read_proc(struct file *filp, char *user_buf, size_t count, loff_t *offp) 
{
    int *exit_code = (int*) filp->private_data;

    if (count < sizeof(*exit_code)) {
        return -EINVAL;
    }

    if (copy_to_user(user_buf, (char*) exit_code, sizeof(*exit_code))) {
        return -EINVAL;
    }

    return sizeof(*exit_code);
}

static int open_proc(struct inode *inodp, struct file *filp) 
{
    filp->private_data = kzalloc(sizeof(int), GFP_KERNEL);
    if (filp->private_data == NULL) {
        return -ENOMEM;
    }
    return 0;
}

static int release_proc(struct inode *inodp, struct file *filp) 
{
    kfree(filp->private_data);
    return 0;
}

static struct file_operations proc_fops = {
    write: write_proc,
    read: read_proc,
    open: open_proc,
    release: release_proc,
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
