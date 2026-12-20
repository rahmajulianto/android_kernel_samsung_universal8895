<p align="center">
  <img src="https://raw.githubusercontent.com/rahmajulianto/android_kernel_samsung_universal8895/nad-10/banner.png" alt="android_kernel_samsung_universal8895" width="100%" />
</p>

# Linux 4.4 Kernel for Samsung Exynos 8895 (universal8895)

Custom Exynos 8895 kernel supporting Samsung Galaxy S8 (`dreamlte` / `SM-G950F`) on both Android 10 (Nusantara 10 LTS) and Android 13 (ArrowOS-HK 13.1 Extended).

- **Maintainer**: `@admsoloraya` ([Telegram](https://t.me/admsoloraya) · [GitHub](https://github.com/rahmajulianto))
- **Branches**: `nad-10`, `arrow-13.1`

## Highlights
- **`nad-10` (Linux 4.4.111 9-in-1)**: BakaSU v4.2.0-rc3, SUSFS v2.4.0, Re:Kernel, Baseband Guard, Droidspaces, NoMount, fgetpriority, VPNHide Next, KInjector + uFrida, `/proc/cmdline` sanitization, and `sdcardfs` / VMA hiding.
- **`arrow-13.1` (Linux 4.4.302)**: BakaSU v4.2.0-rc3 (`uapi: 6`), SUSFS v2.4.0 inline hooks, and `/data/adb/*` VMA hiding.

## Changelog
See [CHANGELOG.md](./CHANGELOG.md) for detailed changes per branch.

## Related ROM Release Hubs
- [ArrowOS 13.1 Extended (`arrow-13.1`)](https://github.com/rahmajulianto/arrow13-ext-dreamlte)
- [Nusantara 10 LTS (`nad-10`)](https://github.com/rahmajulianto/nusantara10-dreamlte)

## Upstream Sources & Attribution
This repository is derived from and credits the following upstream projects:
- [8890q/android_kernel_samsung_universal8895 (`lineage-20.0`)](https://github.com/8890q/android_kernel_samsung_universal8895/tree/lineage-20.0)
- [exynos8895/android_kernel_samsung_universal8895 (`lineage-17.1`)](https://github.com/exynos8895/android_kernel_samsung_universal8895/tree/lineage-17.1)
- [Baka-SU/BakaSU](https://github.com/Baka-SU/BakaSU)
- [simonpunk/susfs4ksu](https://gitlab.com/simonpunk/susfs4ksu)
