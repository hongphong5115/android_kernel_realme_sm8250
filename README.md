# Realme GT Neo 2 (`RMX3370` / `bitra`) — Android 13 / Realme UI 4.0 Kernel (`4.19.157`)

Custom Linux `4.19.157` kernel for **Realme GT Neo 2 (`RMX3370` / `SM8250`)** running Android 13 / Realme UI 4.0 (`RMX3370_13.1.0.1100`), based on [`ermyltsor/android_kernel_realme_sm8250`](https://github.com/ermyltsor/android_kernel_realme_sm8250) (`rui4.0`).

Companion flashing, EDL 9008 recovery, and sensor fix toolkit: [`hongphong5115/realmeNeo2-toolkit`](https://github.com/hongphong5115/realmeNeo2-toolkit).

## Branches & Releases

| Branch | Latest Tag / Release | Description |
| :--- | :--- | :--- |
| `feat/sukisu-nova-susfs-nomount` *(default / stable)* | [`v4.19.157-rui4-sukisu-419-full-r7`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r7) *(Latest)* | **Main stable release branch:** Full 100% SukiSU-Nova Linux 4.19 backport (`selinux_hide`, `KSU_PREINIT`, `cpu_spoof`, `avc_spoof`, `mount_hide`), SUSFS `v2.4.0`, **NoMount `v2.4.0`** (protocol `24`), KPM (`kpimg v0xe00`), clean `/proc/kallsyms` (`0` leaks), 1:1 stock banner, stock `SMEM_SENSOR` (`SOURCE_NUM=3`) sensor fix, and Image-only AnyKernel3 zip with Auto-Disable AVB 2.0 *(previous baseline tag: [`v4.19.157-rui4-sukisu-kpm`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-kpm))* |
| `feat/sukisu-nova-419-full` *(dev)* | [`v4.19.157-rui4-sukisu-419-full-r7`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r7) | Active development branch for new patches & testing prior to merging into `feat/sukisu-nova-susfs-nomount` (currently in sync with `r7`) |
| `feat/bitra-rui4-clean` | [`v4.19.157-rui4-1to1-clean`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-1to1-clean) | Clean 1:1 stock-option-aligned kernel without root hooks (`vendor/kona-perf_defconfig` verified against stock `RMX3370RU` `/proc/config.gz`) |
| `rui4.0` | — | Upstream baseline source |

## Verified Features (`feat/sukisu-nova-susfs-nomount` / `r7`)

- **1:1 Stock Option Alignment (`vendor/kona-perf_defconfig`):** Wi-Fi (`QCA_CLD_WLAN=y`), audio, and RMNET built-in (`0` runtime `.ko` dependencies); `CONFIG_LTO_NONE=y`; `CONFIG_OPLUS_UX_IM_FLAG=y`, `NET_ACT_BPF=y`, `NET_CLS_MATCHALL=y`; compact `51.93 MiB` `Image` (distributed as an Image-only AnyKernel3 `.zip` to preserve each ROM region's `dtb`/`ramdisk`).
- **1:1 Stock `/proc/version` Banner (`scripts/mkcompile_h`):** Supports `KBUILD_BUILD_COMPILER` so `uname -a` and `/proc/version` match stock `RMX3370RU` byte-for-byte (`#1 SMP PREEMPT Mon Oct 14 18:50:16 CST 2024`) at compile time.
- **Full 1:1 `selinux_hide` (Feature ID `4`) on Linux `4.19.157`:**
  - `ksu_dup_sepolicy_419()` snapshots `policydb` + `sidtab` (`policydb_load_isids`) under `read_lock` discipline before KernelSU mutates live policy, protected by `backup_sepolicy_rwsem` and `smp_store_release`/`smp_load_acquire`.
  - Computes 4.19 `context_add_hash()` before every `sidtab_context_to_sid()`, freezes `status->sequence` / `latest_granting` (preserving `policyload > 0`), and hooks `/sys/fs/selinux/{status,context,access}`, `inode_setxattr`, and all 5 `selinux_setprocattr` branches (`current`, `exec`, `fscreate`, `keycreate`, `sockcreate`).
- **`KSU_PREINIT` Early Runner on Linux `4.19.157`:**
  - Embedded `15 KB` statically-linked `aarch64` `nolibc` `runner.elf` wired into `fs/exec.c` with hardened fallback retry to `/system/bin/init` (`file = NULL` reset, `preinit_fd >= 0`, `NULL` filename guard, NUL-terminated path copy).
- **SukiSU-Nova `6/6` Extensions & `8/8` Features Verified Live:**
  - Extensions: `kpm` (`kpimg v0xe00`), `cpu_spoof` (fixed `bool *vdso_default`, `cpucaps` bit `37`, `clock_mode = 0`, and `< 5.3` `elf_hwcap` OOB guard), `umount_paths`, `dynamic_manager`, `susfs`, `version_spoof`.
  - Features: `su_compat` (cred/sulog leak fixes), `kernel_umount`, `sulog`, `adb_root`, `selinux_hide` (ID `4`), `shell_su_adb_only`, `mount_hide` (ID `16`), `avc_spoof` (ID `10003`, atomic/softirq-safe SID lookup resolved in `cache_sid()`).
- **SUSFS `v2.4.0` & NoMount `v2.4.0`:**
  - SUSFS `v2.4.0` with silent log default (runtime toggleable) and `CMD_SUSFS_SET_SUS_PATH_UID_FILTER` + `pkg_observer.c`.
  - NoMount `v2.4.0` (`fs/nomount/`, protocol version `24`, multipage payload batching, 4.19 `statx`/`getattr` detection).
- **Clean `/proc/kallsyms` (`scripts/kallsyms.c`):**
  - Explicit `ksu_kpm_keep[]` whitelist preserving the 5 KPM runtime API exports (`sukisu_kpm_bridge`, `sukisu_compact_find_symbol`, `sukisu_super_find_struct`, `sukisu_super_access`, `sukisu_super_container_of`), zero-collision namespace prefix + base hiding (`0` leaked KSU/SUSFS/NoMount symbols), and 4 core kernel symbols restored (`anon_inode_mnt`, `get_user_arg_ptr`, `filenametr_cmp`, `filenametr_hash`).
- **Stock RMX3370 SLPI Sensor Devinfo Parity (`drivers/soc/oplus/sensor/`):**
  - Aligned `SOURCE_NUM` to `3` (`sizeof(struct sensor_info) = 6792` / `0x1a88`, matching stock RMX3370 `SMEM_SENSOR` allocation) with bounds-checked `g_chip_old` fallback so all 34 hardware sensors (Accelerometer, Gyroscope, Magnetometer/Compass, Ambient Light, Proximity, Rear Light) and `/proc/sensor/als_cali/*` initialize cleanly across all RMX3370 regions (CN/EU/RU/IN).
- **Auto-Disable AVB 2.0 in AnyKernel3:**
  - AnyKernel3 zip automatically checks `vbmeta`, `vbmeta_system`, and `vbmeta_vendor` (`AVB0` magic + `4096`-byte UFS sector-aligned I/O) and sets `flags |= 0x02` (`VERIFICATION_DISABLED`) before flashing `boot`.

## Build Locally (Ubuntu 22.04 + ZyC Clang 10.0.1)

```bash
export PATH="$HOME/clang-10/bin:$PATH"
make O=out ARCH=arm64 CC=clang LD=ld.lld \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  vendor/kona-perf_defconfig
make O=out ARCH=arm64 CC=clang LD=ld.lld \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  olddefconfig
# Required so KSU_PREINIT compiles runner.elf instead of falling back to -DKSU_NO_PREINIT
make O=out ARCH=arm64 headers_install || true
test -f out/usr/include/linux/unistd.h

export KBUILD_BUILD_VERSION="1"
export KBUILD_BUILD_TIMESTAMP="Mon Oct 14 18:50:16 CST 2024"
export KBUILD_BUILD_USER="root"
export KBUILD_BUILD_HOST="dg02-pool06-kvm9"
export KBUILD_BUILD_COMPILER="clang version 10.0.7 for Android NDK, GNU ld (binutils-2.27-bd24d23f) 2.27.0.20170315"

make -j$(nproc) O=out ARCH=arm64 CC=clang LD=ld.lld \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  Image
```

Patch `out/arch/arm64/boot/Image` with official `kptools-linux` + `kpimg` (`v0xe00`) from `SukiSU-Nova/SukiSU_patch`:

```bash
./kptools-linux -p -i out/arch/arm64/boot/Image -k kpimg -o oImage
./kptools-linux -l -i oImage   # must report patched=true, version=0xe00
```

Package `oImage` into an **Image-only** AnyKernel3 zip (preserve stock `dtb` and `dtbo`).

## GitHub Actions CI

- Trigger **Build Realme GT Neo 2 (RMX3370) RUI 4.0 Kernel** from the **Actions** tab (`workflow_dispatch`) or push a `v*` tag to build (with `headers_install` + `KSU_PREINIT` + 1:1 stock banner), KPM-patch, package an Image-only AnyKernel3 zip (with Auto-Disable AVB 2.0), and publish a Release automatically.
