# Realme GT Neo 2 (`RMX3370` / `bitra`) — Android 13 / Realme UI 4.0 Kernel (`4.19.157`)

Custom Linux `4.19.157` kernel for **Realme GT Neo 2 (`RMX3370` / `SM8250`)** running Android 13 / Realme UI 4.0 (`RMX3370_13.1.0.1100`), based on [`ermyltsor/android_kernel_realme_sm8250`](https://github.com/ermyltsor/android_kernel_realme_sm8250) (`rui4.0`).

Companion flashing, EDL recovery, and sensor fix toolkit: [`hongphong5115/realmeNeo2-toolkit`](https://github.com/hongphong5115/realmeNeo2-toolkit).

## Branches

| Branch | Description |
| :--- | :--- |
| `feat/sukisu-nova-susfs-nomount` *(default)* | Stock-aligned kernel + **SukiSU-Nova v3.0.0** (vendored, 4.19 fixes + `cpu_spoof`) + **SUSFS v2.4.0** + **NoMount v2.4.0** + **KPM** (`kpimg v0xe00`) |
| `feat/bitra-rui4-clean` | Clean 1:1 stock-option-aligned kernel without root hooks (`vendor/kona-perf_defconfig` verified against stock `RMX3370RU` `/proc/config.gz`) |
| `rui4.0` | Upstream baseline source |

## Verified Features (`feat/sukisu-nova-susfs-nomount`)

- **1:1 Stock Option Alignment (`vendor/kona-perf_defconfig`):** Wi-Fi (`QCA_CLD_WLAN=y`), audio, and RMNET kept built-in; `CONFIG_OPLUS_UX_IM_FLAG=y`, `NET_ACT_BPF=y`, `NET_CLS_MATCHALL=y`; `DEBUG_FS=n`, `MODULE_SIG=n`, `CORESIGHT=n`.
- **SukiSU-Nova v3.0.0 (`drivers/kernelsu/`):**
  - 6/6 extensions supported on Android 13 / Linux 4.19: `kpm`, `cpu_spoof` (unlocked for 4.19 via `archdata.vdso_direct`), `umount_paths`, `dynamic_manager`, `susfs`, `version_spoof`.
- **SUSFS v2.4.0:** Full inline hook integration adapted for Linux 4.19 (`fs/namespace.c`, `fs/notify/fdinfo.c`, `ksu_su_compat_enabled` boolean guard).
- **NoMount v2.4.0 (`fs/nomount/`):** VFS path redirection subsystem built-in.
- **KPM Support (`kpimg v0xe00`):** Verified via `kptools-linux` + `kpimg` from `SukiSU-Nova/SukiSU_patch`.

## Build Locally (Ubuntu 22.04 + ZyC Clang 10.0.1)

```bash
export PATH="$HOME/clang-10/bin:$PATH"
make O=out ARCH=arm64 CC=clang LD=ld.lld \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  vendor/kona-perf_defconfig
make -j$(nproc) O=out ARCH=arm64 CC=clang LD=ld.lld \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_ARM32=arm-linux-gnueabi- \
  Image
```

To enable KPM runtime module loading, patch `out/arch/arm64/boot/Image` with `kptools-linux` + `kpimg` (`v0xe00`):

```bash
./kptools-linux -p -i out/arch/arm64/boot/Image -k kpimg -o oImage
./kptools-linux -l -i oImage   # must report patched=true, version=0xe00
```

Package `oImage` (or `Image` for clean builds) into an **Image-only** AnyKernel3 zip (preserve stock `dtb` and `dtbo`).

## GitHub Actions CI

- Trigger **Build Realme GT Neo 2 (RMX3370) RUI 4.0 Kernel** manually from the **Actions** tab (`workflow_dispatch`) or push a `v*` tag to build, KPM-patch, package AnyKernel3 zip, and publish a Release automatically.
