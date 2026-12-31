# Zephyr starter

This is the original build experiment in the repository root. For the Bluetooth controller, open the [Arduino gamepad sketch](../SNES_Gamepad/SNES_Gamepad.ino).

## What happens at boot

![Zephyr starts, calls main(), and ends the main thread when main() returns zero.](boot.svg)

The entire application fits in [six lines of C](../src/main.c). When `main()` returns, Zephyr keeps running. Its [idle thread](https://docs.zephyrproject.org/latest/kernel/services/threads/system_threads.html) runs when there’s nothing else to do.

The application prints nothing and leaves the LEDs alone. The comment about blinking in [`prj.conf`](../prj.conf) is a placeholder. The file sets no options.

## Build for the nRF52840 DK

Follow the [Zephyr setup guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html) through SDK installation. In your activated Zephyr workspace, run these commands to build for the [nRF52840 DK](https://docs.zephyrproject.org/latest/boards/nordic/nrf52840dk/doc/index.html).

```sh
git clone https://github.com/chiamaslab/nrf_to_hid.git
cd nrf_to_hid
west build -b nrf52840dk/nrf52840 .
```

A successful build produces `build/zephyr/zephyr.hex` and `build/zephyr/zephyr.elf`. You can check the build without a board connected.

Build verified with [Zephyr `ff4dc62f0e52`](https://github.com/zephyrproject-rtos/zephyr/commit/ff4dc62f0e52), Zephyr SDK 0.17.0 and west 1.2.0. Neither Zephyr build was flashed during verification.

## Build for the XIAO nRF52840

For the [standard XIAO BLE board](https://docs.zephyrproject.org/latest/boards/seeed/xiao_ble/doc/index.html), use a separate build directory.

```sh
west build -b xiao_ble -d build-xiao .
```

This produces `build-xiao/zephyr/zephyr.uf2`. The default USB vendor and product IDs are for testing only.
