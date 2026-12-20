# Changelog — android_kernel_samsung_universal8895

## Branch `arrow-13.1` (Linux 4.4.302 · 2026-12-19)
- Based on `8890q/android_kernel_samsung_universal8895` (`lineage-20.0`)
- Integrated **BakaSU v4.2.0-rc3** (`CONFIG_KSU=y`, `uapi: 6`)
- Integrated **SUSFS v2.4.0** (`CONFIG_KSU_SUSFS=y`, inline hooks)
- Added kernel-level `/data/adb/*` VMA hiding (`fs/proc/rom_stealth_vma.c`)

## Branch `nad-10` (Linux 4.4.111 9-in-1 · 2026-12-17)
- Based on `exynos8895/android_kernel_samsung_universal8895` (`lineage-17.1`)
- Integrated 9-in-1 stack: BakaSU v4.2.0-rc3 (SELinux Enforcing), SUSFS v2.4.0, Re:Kernel, Baseband Guard, Droidspaces, NoMount, fgetpriority, VPNHide Next, and KInjector + uFrida
- Added boot-time `/proc/cmdline` sanitization (`verifiedbootstate=green`, `warranty_bit=0`, `odin_download=0`)
- Added kernel-level `sdcardfs` hiding (`/sdcard/MT2`, TWRP, Magisk, KernelSU, `/system/addon.d`) and `/data/adb/*` VMA maps hiding
