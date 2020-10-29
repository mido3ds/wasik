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

MODULE_DESCRIPTION("WASIK");
MODULE_AUTHOR("M.Adas, Ahmed.M, Yousry.M, Abdulrahman.K");
MODULE_LICENSE("GPLv3");

static int __init wasik_init(void)
{
    return 0;
}

static void __exit wasik_exit(void)
{
}

module_init(wasik_init);
module_exit(wasik_exit);