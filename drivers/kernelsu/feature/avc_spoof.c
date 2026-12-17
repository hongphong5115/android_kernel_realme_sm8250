#include <linux/security.h>
#include <linux/string.h>

#include "feature/avc_spoof.h"

static u32 su_sid;
static u32 ksu_sid;
static u32 priv_app_sid;
static bool ksu_avc_spoof_enabled = false;

static void ksu_avc_spoof_resolve_sids(void)
{
    u32 tmp;

    if (!priv_app_sid &&
        security_secctx_to_secid("u:r:priv_app:s0", strlen("u:r:priv_app:s0"), &tmp) == 0 && tmp) {
        WRITE_ONCE(priv_app_sid, tmp);
    }
    if (!su_sid &&
        security_secctx_to_secid("u:r:su:s0", strlen("u:r:su:s0"), &tmp) == 0 && tmp) {
        WRITE_ONCE(su_sid, tmp);
    }
    if (!ksu_sid &&
        security_secctx_to_secid("u:r:ksu:s0", strlen("u:r:ksu:s0"), &tmp) == 0 && tmp) {
        WRITE_ONCE(ksu_sid, tmp);
    }
}

void ksu_avc_spoof_handle(u32 *tsid)
{
    u32 target;

    if (likely(!READ_ONCE(ksu_avc_spoof_enabled)) || !tsid)
        return;

    target = READ_ONCE(priv_app_sid);
    if (unlikely(!target)) {
        ksu_avc_spoof_resolve_sids();
        target = READ_ONCE(priv_app_sid);
        if (unlikely(!target))
            return;
    }

    if ((su_sid && *tsid == su_sid) || (ksu_sid && *tsid == ksu_sid))
        *tsid = target;
}

static int avc_spoof_feature_get(u64 *value)
{
    *value = READ_ONCE(ksu_avc_spoof_enabled) ? 1 : 0;
    return 0;
}

static int avc_spoof_feature_set(u64 value)
{
    bool enable = value != 0;

    if (enable)
        ksu_avc_spoof_resolve_sids();

    WRITE_ONCE(ksu_avc_spoof_enabled, enable);
    pr_info("avc_spoof: set to %d\n", enable);
    return 0;
}

static const struct ksu_feature_handler avc_spoof_handler = {
    .feature_id = KSU_FEATURE_AVC_SPOOF,
    .name = "avc_spoof",
    .get_handler = avc_spoof_feature_get,
    .set_handler = avc_spoof_feature_set,
};

void __init ksu_avc_spoof_init(void)
{
    if (ksu_register_feature_handler(&avc_spoof_handler))
        pr_err("Failed to register avc_spoof feature handler\n");
}

void __exit ksu_avc_spoof_exit(void)
{
    ksu_unregister_feature_handler(KSU_FEATURE_AVC_SPOOF);
}
