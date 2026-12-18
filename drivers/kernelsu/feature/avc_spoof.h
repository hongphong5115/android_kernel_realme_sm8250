#ifndef __KSU_H_AVC_SPOOF
#define __KSU_H_AVC_SPOOF

#include <linux/types.h>

void ksu_avc_spoof_init(void);
void ksu_avc_spoof_exit(void);
void ksu_avc_spoof_handle(u32 *tsid);
void ksu_avc_spoof_resolve_sids(void);

#endif
