#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>

#define MAJOR_NUMBER 200
// #define mine;

dev_t dev;
const char *name = "test";

// 设备号注册相关参数
dev_t dev_num;
unsigned int minor_num = 0; // 起始次设备号
unsigned int count = 1;     // 设备数量

#define BUF_SIZE 1024
char device_buf[BUF_SIZE]; // 数据缓冲区

// 驱动注册相关参数
struct cdev my_dev;

// 自动生成设备文件
#define DEVICE_NAME "test_device"  // 设备名称
#define CLASS_NAME "test_class"  // 设备类名称
struct class *test_class;  // 设备类指针
struct device *test_device;  // 设备实例指针

/* 打开设备 */
static int chrtest_open(struct inode *inode, struct file *filp)
{
    /* 用户实现具体功能 */
    printk("my test driver is opened");
    return 0;
}

/* 从设备读取 */
static ssize_t chrtest_read(struct file *filp, char __user *buf, size_t cnt, loff_t *offt)
{
    /* 用户实现具体功能 */
    int ret;
    size_t len = cnt;
    if (len > BUF_SIZE)
        len = BUF_SIZE;

    ret = copy_to_user(buf, device_buf, len);
    printk(KERN_INFO "test driver: read %zu bytes\n", len - ret);

    return len - ret;
}

/* 向设备写数据 */
static ssize_t chrtest_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offt)
{
    int ret;
    size_t len = cnt;
    if (len > BUF_SIZE)
        len = BUF_SIZE;

    ret = copy_from_user(device_buf, buf, len);
    printk(KERN_INFO "test driver: wrote %zu bytes\n", len - ret);
    return len - ret;
}

/* 关闭/释放设备 */
static int chrtest_release(struct inode *inode, struct file *filp)
{
    /* 用户实现具体功能 */
    printk(KERN_INFO "test driver: closed\n");
    return 0;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = chrtest_open,
    .read = chrtest_read,
    .write = chrtest_write,
    .release = chrtest_release,
};

static int __init test_init(void)
{
    int ret;

    // 动态分配设备号
    ret = alloc_chrdev_region(&dev_num, minor_num, count, name);
    if (ret < 0)
    {
        printk("error");
    }

    // 驱动注册
    cdev_init(&my_dev, &fops);
    // 添加到内核
    ret = cdev_add(&my_dev, dev_num, count);
    if (ret < 0)
    {
        printk(KERN_ERR "Failed to add cdev\n");
        unregister_chrdev_region(dev_num, count);
        return ret;
    }

    // 3. 创建设备类（在/sys/class/下）
    test_class = class_create(CLASS_NAME);
    if (IS_ERR(test_class)) {  // 检查类创建是否失败
        printk(KERN_ERR "Failed to create class\n");
        cdev_del(&my_dev);
        unregister_chrdev_region(dev_num, count);
        return PTR_ERR(test_class);  // 返回错误码
    }

    // 4. 创建设备文件（自动在/dev/下生成）
    test_device = device_create(test_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(test_device)) {  // 检查设备创建是否失败
        printk(KERN_ERR "Failed to create device\n");
        class_destroy(test_class);  // 清理类
        cdev_del(&my_dev);
        unregister_chrdev_region(dev_num, count);
        return PTR_ERR(test_device);
    }

    return 0;
}

static void __exit test_exit(void)
{
    // 按与初始化相反的顺序释放资源
    device_destroy(test_class, dev_num);  // 销毁设备文件
    class_destroy(test_class);            // 销毁设备类

    // 1. 从内核中移除字符设备
    cdev_del(&my_dev);
    // 2. 释放设备号
    unregister_chrdev_region(dev_num, count);
    printk(KERN_INFO "test driver unloaded\n");
}

module_init(test_init);
module_exit(test_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("master change");
MODULE_DESCRIPTION("Auto-create device file example");