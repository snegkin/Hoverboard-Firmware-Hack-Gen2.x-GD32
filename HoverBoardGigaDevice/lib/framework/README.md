# GD32 SPL (vendored subset)

Copied from https://github.com/hoverboardhavoc/gd32-pio-spl-package
(branch `hoverboardhavoc/add__PIO_DONT_SET_CLOCK_SOURCE__`, commit 8849cb2) — the package that
`platformio.ini` uses — so that `make` works without PlatformIO. Only the GD32F130 (gd32f1x0)
variant and the CMSIS core headers are included.

`system_gd32f1x0.c` already has the `patch_framework` change from the Makefile applied
(the HXTAL clock define is commented out, the internal IRC8M oscillator is used).

Licenses: GigaDevice SPL — BSD-3-Clause (see the file headers); CMSIS — Apache-2.0.
