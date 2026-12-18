#ifndef __KSU_H_SELINUX_HIDE
#define __KSU_H_SELINUX_HIDE

#include <linux/types.h>

struct file;
struct page;

void ksu_selinux_hide_init(void);
void ksu_selinux_hide_exit(void);
void ksu_selinux_hide_drop_backup_if_unused(void);
void ksu_selinux_hide_handle_second_stage(void);
void ksu_selinux_hide_handle_post_fs_data(void);

bool ksu_selinux_hide_active(void);
struct page *ksu_selinux_hide_get_status_page(struct page *real_status);
ssize_t my_write_context(struct file *file, char *buf, size_t size);
ssize_t my_write_access(struct file *file, char *buf, size_t size);
int my_setprocattr(const char *name, void *value, size_t size);
int ksu_selinux_hide_context_to_sid(const char *scontext, u32 scontext_len, u32 *sid, gfp_t gfp_flags);

#endif
