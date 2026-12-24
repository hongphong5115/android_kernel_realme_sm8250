// SPDX-License-Identifier: GPL-2.0-only
/*
 * Author: andip71, 01.09.2017
 * Version 1.1.0 (IRQ-safe rwlock rework for Linux 4.19)
 *
 * Generic wakelock blocker driver.
 * Exposes /sys/class/misc/boeffla_wakelock_blocker/wakelock_blocker for
 * runtime configuration of semicolon-delimited wakeup source names.
 */

#include <linux/module.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/printk.h>
#include "boeffla_wl_blocker.h"

static DEFINE_RWLOCK(wl_blocker_lock);

static char list_wl[LENGTH_LIST_WL + 1] = {0};
static char list_wl_default[LENGTH_LIST_WL_DEFAULT + 1] = LIST_WL_DEFAULT;
static char list_wl_search[LENGTH_LIST_WL_SEARCH + 1] = {0};

static bool wl_blocker_active;
static bool wl_blocker_debug;

static void build_search_string_locked(void)
{
	size_t len = 0;

	list_wl_search[0] = '\0';
	len += scnprintf(list_wl_search + len, sizeof(list_wl_search) - len, ";");

	if (list_wl_default[0] != '\0')
		len += scnprintf(list_wl_search + len, sizeof(list_wl_search) - len,
				 "%s;", list_wl_default);

	if (list_wl[0] != '\0')
		len += scnprintf(list_wl_search + len, sizeof(list_wl_search) - len,
				 "%s;", list_wl);

	WRITE_ONCE(wl_blocker_active, len > 1);
}

bool boeffla_wl_is_blocked(const struct wakeup_source *ws)
{
	char needle[128];
	unsigned long flags;
	bool blocked = false;
	size_t name_len;

	if (!READ_ONCE(wl_blocker_active) || !ws || !ws->name)
		return false;

	name_len = strnlen(ws->name, sizeof(needle) - 3);
	if (name_len == 0 || name_len >= sizeof(needle) - 3)
		return false;

	needle[0] = ';';
	memcpy(needle + 1, ws->name, name_len);
	needle[name_len + 1] = ';';
	needle[name_len + 2] = '\0';

	read_lock_irqsave(&wl_blocker_lock, flags);
	if (strstr(list_wl_search, needle) != NULL)
		blocked = true;
	read_unlock_irqrestore(&wl_blocker_lock, flags);

	if (blocked && READ_ONCE(wl_blocker_debug))
		pr_info("boeffla_wl_blocker: blocked wakeup source '%s'\n", ws->name);

	return blocked;
}

static ssize_t wakelock_blocker_show(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	unsigned long flags;
	ssize_t ret;

	read_lock_irqsave(&wl_blocker_lock, flags);
	ret = scnprintf(buf, PAGE_SIZE, "%s\n", list_wl);
	read_unlock_irqrestore(&wl_blocker_lock, flags);

	return ret;
}

static ssize_t wakelock_blocker_store(struct device *dev,
				      struct device_attribute *attr,
				      const char *buf, size_t n)
{
	char tmp[LENGTH_LIST_WL + 1];
	char *nl;
	unsigned long flags;

	if (n > LENGTH_LIST_WL)
		return -EINVAL;

	memcpy(tmp, buf, n);
	tmp[n] = '\0';
	nl = strpbrk(tmp, "\r\n");
	if (nl)
		*nl = '\0';

	write_lock_irqsave(&wl_blocker_lock, flags);
	strlcpy(list_wl, tmp, sizeof(list_wl));
	build_search_string_locked();
	write_unlock_irqrestore(&wl_blocker_lock, flags);

	return n;
}

static ssize_t wakelock_blocker_default_show(struct device *dev,
					     struct device_attribute *attr,
					     char *buf)
{
	unsigned long flags;
	ssize_t ret;

	read_lock_irqsave(&wl_blocker_lock, flags);
	ret = scnprintf(buf, PAGE_SIZE, "%s\n", list_wl_default);
	read_unlock_irqrestore(&wl_blocker_lock, flags);

	return ret;
}

static ssize_t wakelock_blocker_default_store(struct device *dev,
					      struct device_attribute *attr,
					      const char *buf, size_t n)
{
	char tmp[LENGTH_LIST_WL_DEFAULT + 1];
	char *nl;
	unsigned long flags;

	if (n > LENGTH_LIST_WL_DEFAULT)
		return -EINVAL;

	memcpy(tmp, buf, n);
	tmp[n] = '\0';
	nl = strpbrk(tmp, "\r\n");
	if (nl)
		*nl = '\0';

	write_lock_irqsave(&wl_blocker_lock, flags);
	strlcpy(list_wl_default, tmp, sizeof(list_wl_default));
	build_search_string_locked();
	write_unlock_irqrestore(&wl_blocker_lock, flags);

	return n;
}

static ssize_t debug_show(struct device *dev,
			  struct device_attribute *attr, char *buf)
{
	unsigned long flags;
	ssize_t ret;

	read_lock_irqsave(&wl_blocker_lock, flags);
	ret = scnprintf(buf, PAGE_SIZE, "debug status: %u\n\n"
			"user list: %s\n"
			"default list: %s\n"
			"active search: %s\n",
			READ_ONCE(wl_blocker_debug),
			list_wl, list_wl_default, list_wl_search);
	read_unlock_irqrestore(&wl_blocker_lock, flags);

	return ret;
}

static ssize_t debug_store(struct device *dev,
			   struct device_attribute *attr,
			   const char *buf, size_t n)
{
	unsigned int val;
	int ret;

	ret = kstrtouint(buf, 10, &val);
	if (ret < 0 || val > 1)
		return -EINVAL;

	WRITE_ONCE(wl_blocker_debug, val != 0);
	return n;
}

static ssize_t version_show(struct device *dev,
			    struct device_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%s\n", BOEFFLA_WL_BLOCKER_VERSION);
}

static DEVICE_ATTR_RW(wakelock_blocker);
static DEVICE_ATTR_RW(wakelock_blocker_default);
static DEVICE_ATTR_RW(debug);
static DEVICE_ATTR_RO(version);

static struct attribute *boeffla_wl_blocker_attributes[] = {
	&dev_attr_wakelock_blocker.attr,
	&dev_attr_wakelock_blocker_default.attr,
	&dev_attr_debug.attr,
	&dev_attr_version.attr,
	NULL
};

static const struct attribute_group boeffla_wl_blocker_control_group = {
	.attrs = boeffla_wl_blocker_attributes,
};

static const struct file_operations boeffla_wl_blocker_fops = {
	.owner = THIS_MODULE,
};

static struct miscdevice boeffla_wl_blocker_control_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "boeffla_wakelock_blocker",
	.fops = &boeffla_wl_blocker_fops,
};

static int __init boeffla_wl_blocker_init(void)
{
	unsigned long flags;
	int ret;

	write_lock_irqsave(&wl_blocker_lock, flags);
	build_search_string_locked();
	write_unlock_irqrestore(&wl_blocker_lock, flags);

	ret = misc_register(&boeffla_wl_blocker_control_device);
	if (ret) {
		pr_err("boeffla_wl_blocker: misc_register failed (%d)\n", ret);
		return ret;
	}

	ret = sysfs_create_group(&boeffla_wl_blocker_control_device.this_device->kobj,
				 &boeffla_wl_blocker_control_group);
	if (ret) {
		pr_err("boeffla_wl_blocker: sysfs_create_group failed (%d)\n", ret);
		misc_deregister(&boeffla_wl_blocker_control_device);
		return ret;
	}

	pr_info("boeffla_wl_blocker: initialized v%s (default: %s)\n",
		BOEFFLA_WL_BLOCKER_VERSION, list_wl_default);
	return 0;
}

static void __exit boeffla_wl_blocker_exit(void)
{
	sysfs_remove_group(&boeffla_wl_blocker_control_device.this_device->kobj,
			   &boeffla_wl_blocker_control_group);
	misc_deregister(&boeffla_wl_blocker_control_device);
}

module_init(boeffla_wl_blocker_init);
module_exit(boeffla_wl_blocker_exit);

MODULE_AUTHOR("andip71");
MODULE_DESCRIPTION("Boeffla generic wakelock blocker driver");
MODULE_VERSION(BOEFFLA_WL_BLOCKER_VERSION);
MODULE_LICENSE("GPL v2");
