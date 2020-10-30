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

struct WasmArgs {
    unsigned int num;
    const char **args;
};

static unsigned int _wasmargs_getNum(const char *args_buf) {
    unsigned int num = 0;
    size_t i = 0;
    for (i = 0; args_buf[i] != '\0'; i++) {
        if (args_buf[i] == '\r') {
            num++;
        }
    }
    return num;
}

static void wasmargs_init(struct WasmArgs *args, char *args_buf) {
    unsigned int i;

    args->num = _wasmargs_getNum(args_buf);
    if (args->num == 0) {
        args->args = NULL;
        return;
    }

    args->args = kmalloc_array(args->num, sizeof(char*), GFP_KERNEL);
    for (i = 0; i < args->num; i++) {
        args->args[i] = strsep(&args_buf, "\r");
    }
}

static void wasmargs_del(struct WasmArgs *args) {
    if (args->args) {
        kfree(args->args);
    }
}

static int wasm_execute(const char *abs_path, const struct WasmArgs *args) {
    int i;

    pr_info("[write_proc] Absolute path: %s\n", abs_path);

    for (i = 0; i < args->num; i++) {
        pr_info("[write_proc] arg[%d]=%s\n", i, args->args[i]);
    }

    pr_info("[write_proc] I will sleep for 5 seconds to simulate executing\n");
    set_current_state(TASK_INTERRUPTIBLE);
	schedule_timeout(5 * HZ);

    return 0;
}

static ssize_t write_proc(struct file *filp, const char *user_buf, size_t count, loff_t *offp)
{
    char *buf;
    struct WasmArgs args;
    int *exit_code = (int*) filp->private_data;

    // i allocate more than count to avoid getting out of buffer 
    // bounds when parsing arguments in wasmargs_init
    if ((buf = kzalloc(count+2, GFP_KERNEL)) == NULL) {
        *exit_code = -ENOMEM;
        goto out;
    }

    if (copy_from_user(buf, user_buf, count)) {
        *exit_code = -EINVAL;
        goto out_mem;
    }

    wasmargs_init(&args, buf + strlen(buf) + 1);

    *exit_code = wasm_execute(buf, &args);

    wasmargs_del(&args);

out_mem:
    kfree(buf);
out:
    return count;
}

static ssize_t read_proc(struct file *filp, char *user_buf, size_t count, loff_t *offp) {
    int *exit_code = (int*) filp->private_data;

    if (count < sizeof(int)) {
        return -EINVAL;
    }

    if (copy_to_user(user_buf, (char*) exit_code, sizeof(int))) {
        return -EINVAL;
    }

    return sizeof(int);
}

static int open_proc(struct inode *inodp, struct file *filp) {
    filp->private_data = kzalloc(sizeof(int), GFP_KERNEL);
    if (filp->private_data == NULL) {
        return -ENOMEM;
    }
    return 0;
}

static int release_proc(struct inode *inodp, struct file *filp) {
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
