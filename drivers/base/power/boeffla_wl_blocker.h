/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Author: andip71, 01.09.2017
 * Version 1.1.0 (IRQ-safe rwlock rework for Linux 4.19)
 *
 * Generic wakelock blocker driver with standard Boeffla sysfs interface:
 *   /sys/class/misc/boeffla_wakelock_blocker/wakelock_blocker
 *   /sys/class/misc/boeffla_wakelock_blocker/version
 *   /sys/class/misc/boeffla_wakelock_blocker/debug
 */

#ifndef _BOEFFLA_WL_BLOCKER_H
#define _BOEFFLA_WL_BLOCKER_H

#include <linux/pm_wakeup.h>

#define BOEFFLA_WL_BLOCKER_VERSION	"1.1.0"

/* Default safe blocklist: eliminate qcom_rx_wakelock suspend aborts */
#define LIST_WL_DEFAULT			"qcom_rx_wakelock"

#define LENGTH_LIST_WL			255
#define LENGTH_LIST_WL_DEFAULT		100
#define LENGTH_LIST_WL_SEARCH		(LENGTH_LIST_WL + LENGTH_LIST_WL_DEFAULT + 5)

#ifdef CONFIG_BOEFFLA_WL_BLOCKER
bool boeffla_wl_is_blocked(const struct wakeup_source *ws);
#else
static inline bool boeffla_wl_is_blocked(const struct wakeup_source *ws)
{
	return false;
}
#endif

#endif /* _BOEFFLA_WL_BLOCKER_H */
