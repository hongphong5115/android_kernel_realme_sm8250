/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _LINUX_OPLUS_CUSTOM_CHARGE_H
#define _LINUX_OPLUS_CUSTOM_CHARGE_H

#include <linux/types.h>

/* Active PD negotiation mode reported by policy_engine.c */
#define OPLUS_PD_MODE_NONE	0
#define OPLUS_PD_MODE_FIXED_5V	1
#define OPLUS_PD_MODE_FIXED_9V	2
#define OPLUS_PD_MODE_PPS	3

/* Safe hardware ceilings for RMX3370 (MP2650 + PM8150B + RK826) */
#define OPLUS_FC_USB_MIN_MA		500
#define OPLUS_FC_USB_MAX_MA		3000
#define OPLUS_FC_USB_DEF_MA		3000

#define OPLUS_FC_PD_MIN_MA		500
#define OPLUS_FC_PD_MAX_MA		3600
#define OPLUS_FC_PD_DEF_MA		3600
#define OPLUS_FC_PD_FIXED_MAX_MA	3000
#define OPLUS_FC_PD_PPS_VBUS_MV		9200
#define OPLUS_FC_PD_MAX_VBUS_MV		9400
#define OPLUS_FC_PD_FCC_MAX_MA		3500
#define OPLUS_FC_PD_TO_9V_VBATT_MV	4250
#define OPLUS_FC_PD_TO_5V_VBATT_MV	4320

#define OPLUS_FC_SDART_MIN_MA		1000
#define OPLUS_FC_SDART_MAX_MA		6500
#define OPLUS_FC_SDART_STEP_MA		500

/* policy_engine.c exports */
extern int oplus_pdo_select(int vbus_mv, int ibus_ma);
extern int oplus_pdo_select_pps(int vbus_mv, int ibus_ma);
extern void oplus_pdo_stop_pps_keepalive(void);
extern int oplus_pdo_get_active_mode(int *vbus_mv, int *ibus_ma);
extern bool oplus_pdo_has_pps_cap(int vbus_mv);

/* oplus_battery_msm8250.c exports */
extern bool oplus_fc_is_ccdetect_inserted(void);

/* oplus_charger.c custom charge control exports */
#ifdef CONFIG_OPLUS_CUSTOM_CHARGE_CTRL
extern int oplus_fc_get_pd_enable(void);
extern int oplus_fc_get_pd_use_pps(void);
extern int oplus_fc_get_pd_current_ma(void);
extern int oplus_fc_get_pd_effective_current_ma(void);
extern int oplus_fc_get_superdart_enable(void);
extern int oplus_fc_get_superdart_no_fallback(void);
extern int oplus_fc_get_superdart_current_ma(void);
extern void oplus_fc_mark_vooc_adapter_seen(bool seen);
extern bool oplus_fc_is_no_fallback_suspended(void);
extern void oplus_fc_enforce_no_fallback(void);
extern void oplus_fc_notify_ccdetect_unplug(void);
extern void oplus_fc_shutdown(void);
#else
static inline int oplus_fc_get_pd_enable(void) { return 1; }
static inline int oplus_fc_get_pd_use_pps(void) { return 0; }
static inline int oplus_fc_get_pd_current_ma(void) { return 2000; }
static inline int oplus_fc_get_pd_effective_current_ma(void) { return 2000; }
static inline int oplus_fc_get_superdart_enable(void) { return 1; }
static inline int oplus_fc_get_superdart_no_fallback(void) { return 0; }
static inline int oplus_fc_get_superdart_current_ma(void) { return 0; }
static inline void oplus_fc_mark_vooc_adapter_seen(bool seen) { (void)seen; }
static inline bool oplus_fc_is_no_fallback_suspended(void) { return false; }
static inline void oplus_fc_enforce_no_fallback(void) {}
static inline void oplus_fc_notify_ccdetect_unplug(void) {}
static inline void oplus_fc_shutdown(void) {}
#endif

#endif /* _LINUX_OPLUS_CUSTOM_CHARGE_H */
