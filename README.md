# Realme GT Neo 2 (`RMX3370` / `bitra`) — Android 13 / Realme UI 4.0 Kernel (`4.19.157`)

Custom Linux `4.19.157` kernel for **Realme GT Neo 2 (`RMX3370` / `SM8250`)** running Android 13 / Realme UI 4.0 (`RMX3370_13.1.0.1100`), based on [`ermyltsor/android_kernel_realme_sm8250`](https://github.com/ermyltsor/android_kernel_realme_sm8250) (`rui4.0`).

Companion flashing, EDL 9008 recovery, and sensor fix toolkit: [`hongphong5115/realmeNeo2-toolkit`](https://github.com/hongphong5115/realmeNeo2-toolkit).

## Branches & Releases

| Branch | Latest Tag / Release | Description |
| :--- | :--- | :--- |
| `feat/sukisu-nova-419-full` *(latest / `r12`)* | [`v4.19.157-rui4-sukisu-419-full-r12`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r12) *(Latest)* | **Latest `r12` branch:** Everything in `r11` **+** upgraded built-in **NoMount `v2.4.1`** kernel driver (Bloom-skip child lookup, `readdir` dedupe fix, trimmed `dentry_revalidate`, direct SELinux copy), **MGLRU `0x0003` + `kshrink_slabd`/`multi-kswapd` panic & race fixes**, **90/10 manual Global HBM `0..4095`**, **hard-disabled SDE hardware LTM**, and module-free zero-sysfs **MAX Charging across all protocols** (`USB PC 5V/3A`, `PD Fixed 9V/3A = 27W`, `PD PPS 9.2V/3.6A ≈ 33W`, `SuperDart 65W Auto <90%`) |
| `feat/sukisu-nova-r10` *(merged into `419-full`)* | [`v4.19.157-rui4-sukisu-419-full-r10`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r10) | Feature development branch for `r10` charging & display upgrades |
| `feat/sukisu-nova-r9` *(merged into `419-full`)* | [`v4.19.157-rui4-sukisu-419-full-r9`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r9) | Feature development branch for `r9` upgrades |
| `feat/sukisu-nova-susfs-nomount` *(default / `r7` baseline)* | [`v4.19.157-rui4-sukisu-419-full-r7`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r7) | **Conservative `r7` baseline branch:** Full 100% SukiSU-Nova 4.19 backport, SUSFS `v2.4.0`, NoMount `v2.4.0`, KPM `kpimg v0xe00`, clean `/proc/kallsyms`, 1:1 stock banner, stock `SMEM_SENSOR` (`SOURCE_NUM=3`) sensor fix, and Auto-AVB2 AnyKernel3 (PR #3 reverted cleanly to preserve exact `r7` tree) |
| `feat/sukisu-nova-entropy-opt` *(merged into `419-full`)* | [`v4.19.157-rui4-sukisu-419-full-r8`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r8) | Feature development branch for `r8` optimizations (supersedes `r8-rc1`) |
| `feat/bitra-rui4-clean` | [`v4.19.157-rui4-1to1-clean`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-1to1-clean) | Clean 1:1 stock-option-aligned kernel without root hooks (`vendor/kona-perf_defconfig` verified against stock `RMX3370RU` `/proc/config.gz`) |
| `rui4.0` | — | Upstream baseline source |

## Verified Core Features (`r7` Baseline)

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

## New in `r12` (`feat/sukisu-nova-419-full` — Latest Release)

Built directly on top of `r11` (`f4fea747c489`) with zero regressions to 1:1 stock banner, `/proc/config.gz` spoof (`ae256105...`), KPM `kpimg v0xe00`, SUSFS `v2.4.0`, `34/34` SLPI sensors, or overnight Wi-Fi/idle fixes:

- **NoMount Kernel Driver Upgraded `v2.4.0` → `v2.4.1` (`fs/nomount/`, upstream `maxsteeel/nomount` @ `76dd549067`, protocol `24`):**
  - Adds Bloom-filter skip optimization for negative child lookups (`#154`), per-file `readdir` cursor cookies & duplicate directory entry fix (`#151`), trimmed `dentry_revalidate` hot path, immutable stat fidelity, direct SELinux context copy, and upstream bug fixes (`#147`, `#148`, `#153`).
  - Live-verified on `RMX3370RU` with NoMount userspace `v2.4.1 (900)` (`0` leaked `/proc/kallsyms`, `0` mount leaks, `SELinux Enforcing`, `39/39` active VFS rules).
- **CI Maintenance:** Upgraded GitHub Actions workflow to Node 24 major versions (`checkout@v7`, `cache@v6`, `upload-artifact@v7`, `action-gh-release@v3`).

## Included from `r11` (`v4.19.157-rui4-sukisu-419-full-r11`)

- **MGLRU (`0x0003`) + `kshrink_slabd` / `multi-kswapd` Panic & Race Fixes (`mm/kshrink_slabd.c`, `mm/vmscan.c`):**
  - Fixed a fatal `Oops: 96000005` in `kfree()` called from `try_to_inc_max_seq()` under heavy direct reclaim by preserving per-thread `current->reclaim_state`, tracking explicit `kzalloc` ownership in `alloc_mm_walk()`/`free_mm_walk()`, and restricting `&pgdat->mm_walk` reuse to primary `pgdat->kswapd[0]` for `CONFIG_OPLUS_MULTI_KSWAPD` safety while keeping full MGLRU `0x0003` (`core` + `mm_walk`) active.
  - Serialized `kshrink_slabd` handoff (`shrink_slabd_lock`), pinned non-root `memcg` via `css_tryget_online()`/`css_put()` (with synchronous fallback when busy/offlining), and switched slab accounting to stack-local `worker_reclaim_state` + `atomic_long_t`.
- **90/10 Piecewise Curve for Manual Global HBM `0..4095` (`sde_connector.c`):**
  - Keeps **`0–90%`** of the manual UI brightness range (`1..1842`) on the stock **1:1 Normal** curve (so indoor Auto-Brightness remains 100% stock-accurate instead of doubling), and smoothly ramps the top **`90–100%`** (`1843..2047`) into Global HBM (`2048..4095`, crossing `2048` at ~91%) up to the 12-bit hardware maximum `4095` on the Samsung E4 `AMS662ZS01` panel.
  - Preserves `0 -> 0` (screen off), `1 -> 1` (AOD / min dim), monotonic clamping at `>= 2047 -> 4095`, DC Dimming (`1100`), FOD dimlayer alpha (`oplus_raw_bl`), and zero double-scaling on FOD exit.
- **Charging, Defconfig & CI Hardening:**
  - Aligned `tbatt_pdqc_to_5v_thr` over-temp `9V -> 5V` downgrade check in both PD setup and stage1 (`oplus_battery_msm8250.c`, `oplus_charger.c`), removed stale `r10-rc9` fast-charge Kconfig/AICL/stubs and 7 dead legacy defconfig symbols (byte-identical `out/.config`).
  - Pinned `SukiSU_patch` (`kpimg v0xe00`) & `AnyKernel3` commits with SHA-256 verification, fixed `smartpa_pm.h` trailing newline so `headers_install` exits `0` cleanly, and fixed AVB2 hex log formatting.

## Included from `r10` (`v4.19.157-rui4-sukisu-419-full-r10`)

Built directly on top of `r9` (`d2e122ecb691`) — **100% built-in from boot with zero userspace modules and zero `/sys/kernel/fast_charge` sysfs surface**:

- **Hard-Wired MAX Charging Across All Protocols (`CONFIG_OPLUS_CUSTOM_CHARGE_CTRL=y`, Zero-Sysfs):**
  - **USB PC (5V SDP/CDP):** Automatically unlocks up to **`5V / 3,000 mA`** (with MP2650 `4.535V` hardware AICL preserved and 2S `REG02 = 1,800 mA`).
  - **USB-PD / PPS (3rd-Party Chargers):** Automatically negotiates **`PPS 9.2V / 3,600 mA` (~33W)** on PD 3.0 PPS bricks and **`Fixed 9V / 3,000 mA` (27W)** on 9V PD bricks, keeping `9V / 9.2V PPS` active all the way until `batt_full` (`100%`) without 9V↔5V ping-pong. Ideal for hardware Bypass Charging under heavy load (live-verified `16.57 W` peak / `12.16 W` average straight from PPS 9V into `VSYS` at `0 mA` battery current).
  - **Hardware Safety Guardrails:** Hard ceiling `VBUS <= 9,400 mV` (never negotiates 15V/20V), stock `REG04 <= 4,435 mV/cell`, `REG02 <= 3,500 mA`, and live thermal ladder with `1°C` hysteresis (`<39°C` full `3.6A`, `39–42°C <= 2.5A`, `42–45°C <= 1.8A`, `>=45°C <= 0.6A`).
  - **SuperDart 65W (`RK826`):** Auto MAX `65W` (`6.5A`) below `90%` SOC with stock CV handoff at `>= 90%` and safe 5V fallback on aged/high-IR batteries.
- **Hard-Disabled Qualcomm SDE Hardware LTM (`CONFIG_SDE_DISABLE_LTM=y`):**
  - Removes `SDE_DSPP_LTM` from `sde_hw_catalog.c` and clears `MDSS_INTR_LTM_0_INTR` / `MDSS_INTR_LTM_1_INTR`.
  - Userspace `/vendor/lib64/libsdedrm.so` cleanly enters its built-in no-LTM path (live-verified `DppsServer: LTM Post failed ret -95` `-EOPNOTSUPP`, `0` LTM interrupts, `0` composer crashes), permanently preventing automatic ambient-light gamma washout while saving LTM DMA/IRQ overhead and preserving DC Dimming, HBM, Night Light/PCC, Round Corners, and `60/90/120 Hz` VRR.
- **Unlocked Manual Global HBM `0..4095` (`CONFIG_OPLUS_UNLOCK_HBM_BACKLIGHT=y`):**
  - Unlocks manual brightness up to the 12-bit hardware maximum `4095` on the Samsung E4 `AMS662ZS01` panel even with Auto-Brightness OFF (refined to the `90/10` curve in `r11`).

## Included from `r9` (`v4.19.157-rui4-sukisu-419-full-r9`)

Built directly on top of `r8` (`22648dba2ef7`) with zero regressions to 1:1 stock banner, `/proc/config.gz` spoof (`ae256105...`), KPM `kpimg v0xe00`, SUSFS `v2.4.0`, NoMount `v2.4.0`, `34/34` SLPI sensors, or overnight Wi-Fi/idle fixes:

- **Native `fq` Default Qdisc for TCP BBR:**
  - Enabled `CONFIG_NET_SCH_DEFAULT=y`, `CONFIG_DEFAULT_FQ=y`, `CONFIG_DEFAULT_NET_SCH="fq"` so TCP `BBR` uses native `fq` pacing across all Wi-Fi (`wlan0`) and cellular (`rmnet_data*`) queues instead of falling back to per-socket `hrtimer` over `pfifo_fast`.
- **Backported `ZSTD v1.5.2` & `LZ4 1.9.x` (`LZ4_FAST_DEC_LOOP`):**
  - Upgraded `lib/lz4` to 1.9.x (`LZ4_FAST_DEC_LOOP` enabled on ARM64 Clang) and `lib/zstd` to v1.5.2 (`CONFIG_ZSTD_COMMON` split + all in-tree callers `crypto/zstd`, `f2fs`, `squashfs`, `btrfs`, `pstore`).
  - Live-verified on `RMX3370`: `zram0 [zstd]` achieves `~6.1x` live RAM compression; isolated `zram1` 64 MB real Android ELF/DEX benchmark passes 100% SHA-256 at **`609.5 MB/s` read (`lz4`)** and **`321.6 MB/s` read (`zstd`)**.
- **Backported Paragon `NTFS3` Read/Write & Built-in `CIFS` (SMB3/NAS):**
  - Imported Paragon `fs/ntfs3` for Linux `4.19` (`CONFIG_NTFS3_FS=y`, `CONFIG_NTFS3_LZX_XPRESS=y`, `CONFIG_NTFS3_FS_POSIX_ACL=y`), live-verified full read/write/rename/remount SHA-256 integrity on a block device, and fixed an upstream `I_SYNC` self-deadlock in `ntfs_set_state(NTFS_DIRTY_ERROR)` on `-EIO` (verified `sync` + `umount` return in `51 ms` with zero hang).
  - Enabled built-in `CONFIG_CIFS=y` (`ALLOW_INSECURE_LEGACY`, `XATTR`, `POSIX`, `STATS2`).
- **USB Force Fast Charge (`OPLUS_CHG`):**
  - Added `CONFIG_FORCE_FAST_CHARGE=y` exposing `/sys/kernel/fast_charge/force_fast_charge` (`0/1`, default `1`) and `/sys/kernel/fast_charge/usb_current_ma` (`500..1500 mA`, default `900 mA`), hooking `POWER_SUPPLY_TYPE_USB` (PC USB SDP) only while preserving all OPLUS thermal/LCD/camera/calling/VOOC protections and MP2650 hardware AICL.
- **Scheduler Trim & ARM64 `LSE` Atomics:**
  - Disabled `CONFIG_SCHED_DEBUG` (removes `/proc/sched_debug` overhead on WALT/EAS); confirmed `CONFIG_ARM64_LSE_ATOMICS=y` is actively detected & patched at boot.
- **Clang 10 + KPM `4.19.157` Guardrail Update:**
  - Verified `CONFIG_LTO_CLANG=y` / `CONFIG_THINLTO=y` causes a silent early-boot splash hang on Clang 10 + KPM `kpimg v0xe00` (`4.19.157`); kept `CONFIG_LTO_NONE=y` alongside `CONFIG_JUMP_LABEL=n`, `CONFIG_SHADOW_CALL_STACK=n`, and `CONFIG_RANDOM_TRUST_BOOTLOADER=n`.

## Included from `r8` (`v4.19.157-rui4-sukisu-419-full-r8`)

Built directly on top of `r7` (`7beeff4056ed`) with zero regressions to 1:1 stock banner, `/proc/config.gz` spoof, `0` leaked `/proc/kallsyms`, KPM `kpimg v0xe00`, SUSFS `v2.4.0`, NoMount `v2.4.0`, or `34/34` SLPI sensors:

- **Overnight Idle & Wi-Fi (`qcacld-3.0` + Power):**
  - Default `CFG_DP_RX_WAKELOCK_TIMEOUT` lowered from `50 ms` → `0` and `PANIC_ON_BUG` / `WLAN_WARN_ON_ASSERT` disabled for graceful SSR recovery (`qca6390`).
  - Added IRQ-safe **`boeffla_wl_blocker v1.1.0`** (`/sys/class/misc/boeffla_wakelock_blocker/`) defaulting to blocking `qcom_rx_wakelock` only (eliminates `Abort: Pending Wakeup Sources: qcom_rx_wakelock`; verified QCA6390 PCIe enters `MHI SUSPEND(6)` cleanly).
  - Enabled `CONFIG_WQ_POWER_EFFICIENT_DEFAULT=y` and `CONFIG_PM_WAKELOCKS_GC=y`.
- **Networking, VPN, QoS & ARM64 Hardware Crypto:**
  - TCP Congestion Control: default **`bbr`** (+ `westwood`, `cubic`, `reno`); QoS **`CAKE`**, `FQ`, `FQ_CODEL`, `TBF`; **`IP_SET`** (all bitmap/hash/list types + `NETFILTER_XT_SET`), `NETFILTER_XT_TARGET_HL` (`TTL`/`HL`), `XDP_SOCKETS`, `XFRM_MIGRATE`.
  - Built-in kernel **`WireGuard`** + ARM64 hardware crypto **`chacha20-neon`**, **`xchacha20-neon`**, **`poly1305-neon`**, **`crc32-arm64-ce`**, and **`crc32c-arm64-ce`** (all prioritized above generic software fallbacks).
- **Memory, Debug & Unused-LSM Trim (`MGLRU`):**
  - Enabled **`CONFIG_LRU_GEN_ENABLED=y`** (`MGLRU = 0x0003`, verified alongside `HYBRIDSWAP` + `zram0`).
  - Disabled unused desktop LSMs (`CONFIG_SECURITY_SMACK`, `CONFIG_SECURITY_APPARMOR`), `CONFIG_SCHED_AUTOGROUP`, and debug overhead (`CONFIG_SLUB_DEBUG`, `CONFIG_KMALLOC_DEBUG`, `CONFIG_VMALLOC_DEBUG`, `CONFIG_DEBUG_LIST`, `CONFIG_SCHEDSTATS`) while explicitly preserving all `CGROUPS`/`AUDIT`/`SECURITYFS`/`SELINUX`/`OPLUS_HEALTHINFO`/`DEBUG_INFO` dependencies.
- **Filesystems, Bluetooth & Peripherals:**
  - Filesystems & compression: `ISO9660` (`JOLIET`, `ZISOFS`), `UDF`, `SquashFS` (`gzip`/`lz4`/`lzo`/`xz`/`zstd` + `xattr`), `CUSE` (`/dev/cuse`), `F2FS_FS_COMPRESSION` (`LZO`/`LZ4`/`ZSTD`), `CRYPTO_LZ4HC`, `RD_LZ4`, `USERFAULTFD`, `UNICODE`.
  - Bluetooth & USB OTG: `BT_RFCOMM` (+ TTY), `BT_BNEP`, `BT_HIDP`; USB Serial `CH341`/`PL2303`, `USB_NET_RNDIS_HOST`, `USB_CONFIGFS_F_UAC1`, and extra HID gamepads/tablets (`Steam`, `Wacom`, `Wiimote`, `DragonRise`, `GreenAsia`, `PantherLord`).
- **Known `4.19.157` + KPM / Qualcomm Guardrails (intentionally kept OFF):**
  - `CONFIG_JUMP_LABEL=n` (collides with `kpimg` `tcp_init_sock` map anchor on Clang 10 + `RELR`), `CONFIG_SHADOW_CALL_STACK=n` (breaks ARM64 `x18` KPM ABI), `CONFIG_LTO_CLANG=n` / `CONFIG_THINLTO=n` (early-boot splash hang on Clang 10 + KPM `4.19.157`; keep `CONFIG_LTO_NONE=y`), `CONFIG_RANDOM_TRUST_BOOTLOADER=n` (conflicts with Qualcomm `drivers/soc/qcom/early_random.c` calling `add_hwgenerator_randomness()` twice in `setup_arch()` before kthreads exist).

## Build Locally (Ubuntu 22.04 + ZyC Clang 10.0.1)

```bash
export PATH="$HOME/clang-10/bin:$PATH"
make O=out ARCH=arm64 CC=clang LD=ld.lld \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  vendor/kona-perf_defconfig
make O=out ARCH=arm64 CC=clang LD=ld.lld \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  olddefconfig
# Required so KSU_PREINIT compiles runner.elf instead of falling back to -DKSU_NO_PREINIT
make O=out ARCH=arm64 CC=clang LD=ld.lld headers_install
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
