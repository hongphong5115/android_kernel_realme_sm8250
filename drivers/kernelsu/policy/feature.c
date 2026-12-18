#define KSU_FEATURE_SLOT_AVC_SPOOF KSU_FEATURE_MAX
#define KSU_FEATURE_SLOT_MAX (KSU_FEATURE_MAX + 1)

static const struct ksu_feature_handler *feature_handlers[KSU_FEATURE_SLOT_MAX];

static DEFINE_MUTEX(feature_mutex);

static const char *const feature_names[KSU_FEATURE_SLOT_MAX] = {
    [KSU_FEATURE_SU_COMPAT] = "su_compat",
    [KSU_FEATURE_KERNEL_UMOUNT] = "kernel_umount",
    [KSU_FEATURE_SULOG] = "sulog",
    [KSU_FEATURE_ADB_ROOT] = "adb_root",
    [KSU_FEATURE_SELINUX_HIDE] = "selinux_hide",
    [KSU_FEATURE_SHELL_SU_ADB_ONLY] = "shell_su_adb_only",
    [KSU_FEATURE_MOUNT_HIDE] = "mount_hide",
    [KSU_FEATURE_SLOT_AVC_SPOOF] = "avc_spoof",
};

static inline int ksu_feature_id_to_slot(u32 feature_id)
{
    if (feature_id < KSU_FEATURE_MAX)
        return (int)feature_id;
    if (feature_id == KSU_FEATURE_AVC_SPOOF)
        return KSU_FEATURE_SLOT_AVC_SPOOF;
    return -EINVAL;
}

// Features forced by boot config. Written only while parsing module params
// (before kernelsu_init), read-only afterwards.
static u64 forced_values[KSU_FEATURE_SLOT_MAX];
static DECLARE_BITMAP(forced_mask, KSU_FEATURE_SLOT_MAX);
// Forced features whose value has not been applied successfully yet
static DECLARE_BITMAP(forced_pending, KSU_FEATURE_SLOT_MAX);

static int parse_feature_slot(const char *name, u32 *slot, u32 *id)
{
    u32 i, parsed_id;
    int s;

    if (!kstrtou32(name, 10, &parsed_id)) {
        s = ksu_feature_id_to_slot(parsed_id);
        if (s < 0)
            return -EINVAL;
        *slot = (u32)s;
        *id = parsed_id;
        return 0;
    }

    for (i = 0; i < KSU_FEATURE_SLOT_MAX; i++) {
        if (feature_names[i] && !strcmp(name, feature_names[i])) {
            *slot = i;
            *id = (i == KSU_FEATURE_SLOT_AVC_SPOOF) ? KSU_FEATURE_AVC_SPOOF : i;
            return 0;
        }
    }

    return -EINVAL;
}

// force_feature=<name|id>:<value>[,<name|id>:<value>...]
// May be specified multiple times. Invalid entries are skipped instead of
// failing, as a param error would prevent KernelSU from loading at all.
// This may run before the slab allocator is up (built-in), so don't allocate.
static int force_feature_param_set(const char *val, const struct kernel_param *kp)
{
    char name[32], num[24];
    const char *p = val, *end, *sep;
    size_t name_len, num_len;
    u32 slot, id;
    u64 value;

    if (!val) {
        return 0;
    }

    for (; *p; p = *end ? end + 1 : end) {
        end = strchrnul(p, ',');
        if (end == p) {
            continue;
        }

        sep = memchr(p, ':', end - p);
        name_len = sep ? sep - p : 0;
        num_len = sep ? end - sep - 1 : 0;
        if (!name_len || name_len >= sizeof(name) || !num_len || num_len >= sizeof(num)) {
            pr_err("feature: invalid force_feature entry '%.*s'\n", (int)(end - p), p);
            continue;
        }

        memcpy(name, p, name_len);
        name[name_len] = '\0';
        memcpy(num, sep + 1, num_len);
        num[num_len] = '\0';

        if (parse_feature_slot(name, &slot, &id) || kstrtou64(num, 0, &value)) {
            pr_err("feature: invalid force_feature entry '%s:%s'\n", name, num);
            continue;
        }

        forced_values[slot] = value;
        set_bit(slot, forced_mask);
        set_bit(slot, forced_pending);
        pr_info("feature: %s (id=%u) forced to %llu\n", feature_names[slot], id, value);
    }

    return 0;
}

static const struct kernel_param_ops force_feature_param_ops = {
    // A bare `force_feature` would otherwise fail parse_args() and the whole module load
    .flags = KERNEL_PARAM_OPS_FL_NOARG,
    .set = force_feature_param_set,
};
module_param_cb(force_feature, &force_feature_param_ops, NULL, 0);

int __init ksu_register_feature_handler(const struct ksu_feature_handler *handler)
{
    int slot;

    if (!handler) {
        pr_err("feature: register handler is NULL\n");
        return -EINVAL;
    }

    slot = ksu_feature_id_to_slot(handler->feature_id);
    if (slot < 0) {
        pr_err("feature: invalid feature_id %u\n", handler->feature_id);
        return -EINVAL;
    }

    if (!handler->get_handler && !handler->set_handler) {
        pr_err("feature: no handler provided for feature %u\n", handler->feature_id);
        return -EINVAL;
    }

    mutex_lock(&feature_mutex);

    if (feature_handlers[slot]) {
        pr_warn("feature: handler for %u already registered, overwriting\n", handler->feature_id);
    }

    feature_handlers[slot] = handler;

    pr_info("feature: registered handler for %s (id=%u)\n", handler->name ? handler->name : "unknown",
            handler->feature_id);

    mutex_unlock(&feature_mutex);
    return 0;
}

int ksu_unregister_feature_handler(u32 feature_id)
{
    int ret = 0;
    int slot = ksu_feature_id_to_slot(feature_id);

    if (slot < 0) {
        pr_err("feature: invalid feature_id %u\n", feature_id);
        return -EINVAL;
    }

    mutex_lock(&feature_mutex);

    if (!feature_handlers[slot]) {
        pr_warn("feature: no handler registered for %u\n", feature_id);
        ret = -ENOENT;
        goto out;
    }

    feature_handlers[slot] = NULL;

    pr_info("feature: unregistered handler for id=%u\n", feature_id);

out:
    mutex_unlock(&feature_mutex);
    return ret;
}

int ksu_get_feature(u32 feature_id, u64 *value, bool *supported)
{
    int ret = 0;
    int slot = ksu_feature_id_to_slot(feature_id);
    const struct ksu_feature_handler *handler;

    if (slot < 0) {
        pr_err("feature: invalid feature_id %u\n", feature_id);
        return -EINVAL;
    }

    if (!value || !supported) {
        pr_err("feature: invalid parameters\n");
        return -EINVAL;
    }

    mutex_lock(&feature_mutex);

    handler = feature_handlers[slot];

    if (!handler) {
        *supported = false;
        *value = 0;
        pr_debug("feature: feature %u not supported\n", feature_id);
        goto out;
    }

    *supported = true;

    if (!handler->get_handler) {
        pr_warn("feature: no get_handler for feature %u\n", feature_id);
        ret = -EOPNOTSUPP;
        goto out;
    }

    ret = handler->get_handler(value);
    if (ret) {
        pr_err("feature: get_handler for %u failed: %d\n", feature_id, ret);
    }

out:
    mutex_unlock(&feature_mutex);
    return ret;
}

int ksu_set_feature(u32 feature_id, u64 value)
{
    int ret = 0;
    int slot = ksu_feature_id_to_slot(feature_id);
    const struct ksu_feature_handler *handler;

    if (slot < 0) {
        pr_err("feature: invalid feature_id %u\n", feature_id);
        return -EINVAL;
    }

    if (test_bit(slot, forced_mask)) {
        pr_warn("feature: feature %u is forced by boot config\n", feature_id);
        return -EPERM;
    }

    mutex_lock(&feature_mutex);

    handler = feature_handlers[slot];

    if (!handler) {
        pr_err("feature: feature %u not registered\n", feature_id);
        ret = -EOPNOTSUPP;
        goto out;
    }

    if (!handler->set_handler) {
        pr_warn("feature: no set_handler for feature %u\n", feature_id);
        ret = -EOPNOTSUPP;
        goto out;
    }

    ret = handler->set_handler(value);
    if (ret) {
        pr_err("feature: set_handler for %u failed: %d\n", feature_id, ret);
    }

out:
    mutex_unlock(&feature_mutex);
    return ret;
}

bool ksu_feature_is_forced(u32 feature_id)
{
    int slot = ksu_feature_id_to_slot(feature_id);
    return slot >= 0 && test_bit(slot, forced_mask);
}

void ksu_feature_apply_forced(void)
{
    const struct ksu_feature_handler *handler;
    unsigned int slot;
    int ret;

    mutex_lock(&feature_mutex);

    for_each_set_bit (slot, forced_pending, KSU_FEATURE_SLOT_MAX) {
        handler = feature_handlers[slot];
        if (!handler || !handler->set_handler) {
            continue;
        }

        ret = handler->set_handler(forced_values[slot]);
        if (ret) {
            pr_warn("feature: apply forced %s=%llu failed: %d\n", feature_names[slot], forced_values[slot], ret);
            continue;
        }

        clear_bit(slot, forced_pending);
        pr_info("feature: applied forced %s=%llu\n", feature_names[slot], forced_values[slot]);
    }

    mutex_unlock(&feature_mutex);
}

void __init ksu_feature_init(void)
{
    int i;

    for (i = 0; i < KSU_FEATURE_SLOT_MAX; i++) {
        feature_handlers[i] = NULL;
    }

    pr_info("feature: feature management initialized\n");
}

void __exit ksu_feature_exit(void)
{
    int i;

    mutex_lock(&feature_mutex);

    for (i = 0; i < KSU_FEATURE_SLOT_MAX; i++) {
        feature_handlers[i] = NULL;
    }

    mutex_unlock(&feature_mutex);

    pr_info("feature: feature management cleaned up\n");
}
