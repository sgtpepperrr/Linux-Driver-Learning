#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/version.h>
#include <linux/mutex.h>

#define DEVICE_NAME "mydev"
#define CLASS_NAME  "mydev_class"

// static int major;                    // 主设备号
static dev_t dev_num;                // 设备号 (major + minor)
static struct cdev my_cdev;
static struct class *my_class;
static struct device *my_device;

static char dev_buffer[1024];        // 驱动内部缓冲区
static size_t buffer_len = 0;        // 当前缓冲区有效长度

static DEFINE_MUTEX(mydev_lock);

// 文件操作函数
static int mydev_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydev: device opened\n");
    return 0;
}

static int mydev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mydev: device closed\n");
    return 0;
}

static ssize_t mydev_read(struct file *file, char __user *user_buf,
                          size_t count, loff_t *ppos)
{
    ssize_t ret;

    if (mutex_lock_interruptible(&mydev_lock))
        return -ERESTARTSYS;

    if (*ppos >= buffer_len) {
        ret = 0;
        goto out;
    }

    if (count > buffer_len - *ppos)
        count = buffer_len - *ppos;

    if (copy_to_user(user_buf, dev_buffer + *ppos, count)) {
        ret = -EFAULT;
        goto out;
    }

    *ppos += count;
    printk(KERN_INFO "mydev: read %zu bytes\n", count);
    ret = count;

out:
    mutex_unlock(&mydev_lock);
    return ret;
}

static ssize_t mydev_write(struct file *file, const char __user *user_buf,
                           size_t count, loff_t *ppos)
{
    ssize_t ret;

    if (count == 0)
        return 0;

    if (count > sizeof(dev_buffer))
        return -ENOSPC;

    if (mutex_lock_interruptible(&mydev_lock))
        return -ERESTARTSYS;
    
    if (copy_from_user(dev_buffer, user_buf, count)) {
        ret = -EFAULT;
        goto out;
    }

    buffer_len = count;
    printk(KERN_INFO "mydev: received %zu bytes: %.*s\n", count, (int)count, dev_buffer);
    ret = count;

out:
    mutex_unlock(&mydev_lock);
    return ret;
}

// 文件操作结构体
static const struct file_operations mydev_fops = {
    .owner   = THIS_MODULE,
    .open    = mydev_open,
    .release = mydev_release,
    .read    = mydev_read,
    .write   = mydev_write,
};

// 模块初始化
static int __init mydev_init(void)
{
    int ret;

    // 动态分配主设备号（现代推荐方式）
    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ERR "mydev: alloc_chrdev_region failed\n");
        return ret;
    }

    // 初始化 cdev
    cdev_init(&my_cdev, &mydev_fops);
    ret = cdev_add(&my_cdev, dev_num, 1);
    if (ret < 0) {
        printk(KERN_ERR "mydev: cdev_add failed\n");
        goto unregister;
    }

    // 创建类
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    my_class = class_create(CLASS_NAME);
#else
    my_class = class_create(THIS_MODULE, CLASS_NAME);
#endif

    if (IS_ERR(my_class)) {
        ret = PTR_ERR(my_class);
        goto del_cdev;
    }

    // 创建设备节点 /dev/mydev
    my_device = device_create(my_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(my_device)) {
        ret = PTR_ERR(my_device);
        goto destroy_class;
    }

    printk(KERN_INFO "mydev: loaded successfully! Major = %d\n", MAJOR(dev_num));
    return 0;

destroy_class:
    class_destroy(my_class);
del_cdev:
    cdev_del(&my_cdev);
unregister:
    unregister_chrdev_region(dev_num, 1);
    return ret;
}

// 模块卸载
static void __exit mydev_exit(void)
{
    if (my_device)
        device_destroy(my_class, dev_num);
    if (my_class)
        class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);
    printk(KERN_INFO "mydev: module unloaded\n");
}

module_init(mydev_init);
module_exit(mydev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jade");
MODULE_DESCRIPTION("Simple character device driver for learning");
MODULE_VERSION("1.0");
