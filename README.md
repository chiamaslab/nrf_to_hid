# nRF to HID

<img align="right" width="16%" src="docs/return-key.jpg" alt="A Return key floating above a microcontroller">

This is a small Zephyr project for experimenting with a Nordic nRF chip as a Human Interface Device (HID).

**Current status** — The firmware builds for the nRF52840 DK. The only thing it returns so far is `0`. It doesn't use the radio or send HID reports yet.

<br clear="right">

## What happens at boot

![Zephyr starts, calls main(), and ends the main thread when main() returns zero.](docs/boot.svg)

The entire application fits in [six lines of C](src/main.c). When `main()` returns, Zephyr keeps running. Its [idle thread](https://docs.zephyrproject.org/latest/kernel/services/threads/system_threads.html) runs when there’s nothing else to do.

The application prints nothing and leaves the LEDs alone. The comment about blinking in [`prj.conf`](prj.conf) is a placeholder. The file sets no options.

## Build for the nRF52840 DK

Follow the [Zephyr setup guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html) through SDK installation. In your activated Zephyr workspace, run these commands to build for the [nRF52840 DK](https://docs.zephyrproject.org/latest/boards/nordic/nrf52840dk/doc/index.html).

```sh
git clone https://github.com/chiamaslab/nrf_to_hid.git
cd nrf_to_hid
west build -b nrf52840dk/nrf52840 .
```

A successful build produces `build/zephyr/zephyr.hex` and `build/zephyr/zephyr.elf`. You can check the build without a board connected.

Build verified with [Zephyr `ff4dc62f0e52`](https://github.com/zephyrproject-rtos/zephyr/commit/ff4dc62f0e52), Zephyr SDK 0.17.0 and west 1.2.0. Hardware behavior is untested.

## SNES controller mod

The blue board just to the right of the battery has a red ceramic antenna. Its diagonal chip, two buttons and pin labels match the [Waveshare ESP32-S3-Zero layout](https://docs.waveshare.com/ESP32-S3-Zero#pinout). The Zephyr build above targets a different board, the Nordic nRF52840 DK.

![SNES controller mod showing the open shell, battery, wiring and blue microcontroller board with a red antenna](docs/snes-controller-mod.jpg)
