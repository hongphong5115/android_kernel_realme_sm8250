# Realme GT Neo 2 (`RMX3370` / `bitra`) — Android 13 / Realme UI 4.0 Kernel (`4.19.157`)

Custom Linux `4.19.157` kernel for **Realme GT Neo 2 (`RMX3370` / `SM8250`)** running Android 13 / Realme UI 4.0 (`RMX3370_13.1.0.1100`), based on [`ermyltsor/android_kernel_realme_sm8250`](https://github.com/ermyltsor/android_kernel_realme_sm8250) (`rui4.0`).

Companion flashing, EDL 9008 recovery, and sensor fix toolkit: [`hongphong5115/realmeNeo2-toolkit`](https://github.com/hongphong5115/realmeNeo2-toolkit).

## Branches & Tags

| Branch | Tag / Release | Description |
| :--- | :--- | :--- |
| `feat/sukisu-nova-419-full` | [`v4.19.157-rui4-sukisu-419-full-r6`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-419-full-r6) | **Full 100% SukiSU-Nova Linux 4.19 backport:** Full 1:1 `selinux_hide` (ID `4`) on `struct selinux_ss`, `KSU_PREINIT` early runner, 3 `cpu_spoof` 4.19 bug fixes, `avc_spoof` (ID `10003`), silent SUSFS log default, KPM `kpimg v0xe00`, SUSFS `v2.4.0`, NoMount `v2.4.0` |
| `feat/sukisu-nova-susfs-nomount` *(default)* | [`v4.19.157-rui4-sukisu-kpm`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-sukisu-kpm) | Stable stock-aligned kernel + SukiSU-Nova v3.0.0 + SUSFS `v2.4.0` + NoMount `v2.3.1` + KPM (`kpimg v0xe00`) |
| `feat/bitra-rui4-clean` | [`v4.19.157-rui4-1to1-clean`](https://github.com/hongphong5115/android_kernel_realme_sm8250/releases/tag/v4.19.157-rui4-1to1-clean) | Clean 1:1 stock-option-aligned kernel without root hooks (`vendor/kona-perf_defconfig` verified against stock `RMX3370RU` `/proc/config.gz`) |
| `rui4.0` | — | Upstream baseline source |

## Verified Features (`feat/sukisu-nova-419-full`)

- **1:1 Stock Option Alignment (`vendor/kona-perf_defconfig`):** Wi-Fi (`QCA_CLD_WLAN=y`), audio, and RMNET built-in; `CONFIG_LTO_NONE=y`; `CONFIG_OPLUS_UX_IM_FLAG=y`, `NET_ACT_BPF=y`, `NET_CLS_MATCHALL=y`; identical `51.93 MiB` `Image` footprint (`71,286,784` bytes `boot.img`) to the stable `#5` baseline.
- **Full 1:1 `selinux_hide` (Feature ID `4`) on Linux `4.19.157`:**
  - `ksu_dup_sepolicy_419()` snapshots `policydb` + `sidtab` (`policydb_load_isids`) under `read_lock` discipline (zero sleep-in-atomic) before KernelSU mutates live policy.
  - Captures frozen stock `fake_status` page (`sequence=0, enforcing=1`) and hooks `/sys/fs/selinux/{status,context,access}` and `/proc/self/attr/current` (`selinux_setprocattr`).
  - Verified live: unprivileged app UIDs see frozen `sequence=0` and receive `EINVAL` for `u:r:ksu:s0` / `u:object_r:ksu_file:s0`, while stock contexts succeed and root retains full access.
- **`KSU_PREINIT` Early Runner on Linux `4.19.157`:**
  - Embedded `15 KB` statically-linked `aarch64` `nolibc` `runner.elf` wired into `fs/exec.c` (`ksu_setup_preinit_file` + `ksu_preinit_handle_post_execveat` with fallback retry to `/system/bin/init`).
  - Verified live in `dmesg`: `preinit: runner staged (15120 bytes)` -> `preinit: exec runner via /proc/self/fd/5`.
- **SukiSU-Nova `6/6` Extensions & `8/8` Features Verified Live:**
  - Extensions: `kpm` (`kpimg v0xe00`, `0` logcat errors), `cpu_spoof` (fixed 1-byte `bool *vdso_default`, removed bogus `ARM64_WORKAROUND_1418040=37` clash with `1542419`, fixed inverted 4.19 `vdso_data->clock_mode = 0`), `umount_paths`, `dynamic_manager`, `susfs`, `version_spoof`.
  - Features: `su_compat`, `kernel_umount`, `sulog`, `adb_root`, `selinux_hide` (ID `4`), `shell_su_adb_only`, `mount_hide` (ID `16`), `avc_spoof` (ID `10003`).
- **SUSFS `v2.4.0` (silent log default, runtime toggleable) & NoMount `v2.4.0` (`fs/nomount/`).**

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
make -j$(nproc) O=out ARCH=arm64 CC=clang LD=ld.lld \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  Image
```

Patch `out/arch/arm64/boot/Image` with official `kptools-linux` + `kpimg` (`v0xe00`) from `SukiSU-Nova/SukiSU_patch`:

```bash
./kptools-linux -p -i out/arch/arm64/boot/Image -k kpimg -o oImage
./kptools-linux -l -i oImage   # must report patched=true, version=0xe00
```

Package `oImage` into an **Image-only** AnyKernel3 zip (preserve stock `dtb` and `dtbo`).

## GitHub Actions CI

- Trigger **Build Realme GT Neo 2 (RMX3370) RUI 4.0 Kernel** from the **Actions** tab (`workflow_dispatch`) or push a `v*` tag to build (with `headers_install` + `KSU_PREINIT`), KPM-patch, package an Image-only AnyKernel3 zip, and publish a Release automatically.
