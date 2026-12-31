# nRF to HID · SNES Gamepad 002

<img align="right" width="23%" src="docs/snes-gamepad.jpg" alt="SNES-style controller with an exposed circuit board, soldered jumpers and radio waves">

I put a **Seeed Studio XIAO nRF52840** inside an SNES controller to turn it into a Bluetooth Low Energy gamepad.

The Arduino sketch reads the D-pad and eight buttons. Press up and right together and the host gets one diagonal direction. Hold it there and the sketch waits for a change before sending another HID report.

[**Arduino sketch**](SNES_Gamepad/SNES_Gamepad.ino) · [Build](#build-the-gamepad) · [Bench photos](#power-test) · [Changelog](CHANGELOG.md)

<br clear="right">

## Power test

On January 22, 2025, channel 2 of the bench supply showed **3.996 V, 3 mA and 12 mW**. The top row shows the supply settings. The reading comes from the lower **OUT** panel.

| Bench supply and XIAO | Wiring at the board |
| --- | --- |
| [![Channel 2 showing 3.996 V, 0.003 A and 0.012 W with the XIAO below the display](docs/hardware/bench-power.jpg)](docs/hardware/bench-power.jpg) | [![Wired board with the Seeed Studio XIAO nRF52840 marking visible](docs/hardware/xiao-wiring.jpg)](docs/hardware/xiao-wiring.jpg) |

The photo predates the February sketch. It captures one moment with no record of the operating mode, so it can’t establish sleep current, average power or battery life.

## Build the gamepad

Start with [`SNES_Gamepad.ino`](SNES_Gamepad/SNES_Gamepad.ino). **Revision 0004**, saved February 5, 2025, is the newest recovered Arduino sketch. The original IDE settings identify the standard XIAO nRF52840 and Seeed nRF52 Boards 1.1.9. No upload log confirms the exact revision installed in the controller.

1. Follow [Seeed’s Arduino setup guide](https://wiki.seeedstudio.com/XIAO_BLE/#software-setup) to add its board package index.
2. Install **Seeed nRF52 Boards 1.1.9** in Boards Manager. This sketch uses the Bluefruit library supplied with that core.
3. Select **Seeed XIAO nRF52840**, open the sketch and click **Verify**. To run it on a wired controller, select the board’s USB port and click **Upload**.
4. Open Bluetooth settings and look for **SNES Gamepad 002**. Connect within the first minute. In a gamepad tester, check all eight directions, button presses and releases.

With the board package installed, you can also compile from the repository root.

```sh
arduino-cli compile --fqbn Seeeduino:nrf52:xiaonRF52840 SNES_Gamepad
```

## Inputs and sleep

The sketch uses internal pull-ups. A low input means pressed. These are Arduino pin numbers in the order the sketch reads them.

| Control | Arduino pins | HID output |
| --- | --- | --- |
| D-pad, up / right / down / left | 5, 1, 3, 2 | Eight directions plus center |
| Buttons 1 through 8 | 0, 4, 6, 7, 8, 9, 19, 20 | Bits 0 through 7 |
| Sleep and wake | 10 | Local control |

**Check the last two button connections before wiring.** The [Seeed 1.1.9 pin map](https://github.com/Seeed-Studio/Adafruit_nRF52_Arduino/blob/1.1.9/variants/Seeed_XIAO_nRF52840/variant.cpp#L32-L50) maps 19 and 20 to P1.10 and P1.00. The NFC pads use 30 and 31. The photos don’t establish where buttons 7 and 8 were soldered.

- **Connected** — Press and release D10 to sleep. The sketch also sleeps after ten minutes without an ordinary button press. Holding an ordinary button keeps it awake. D-pad movement alone leaves the timer running.
- **Disconnected** — The one-minute timer starts when advertising first begins at boot. A disconnect after that minute can put the board to sleep immediately.
- **Asleep** — Pulling D10 low wakes the board and restarts the sketch.

## Debug pads and probes

The four round pads near USB-C let the probe tips make contact without a permanent header. Compare the [labeled pad guide](docs/hardware/xiao-pad-guide.jpg) with the underside of the board and the probe setup below.

| Bare board | PCBite probes | Contact detail |
| --- | --- | --- |
| [![Back of the XIAO with the four round pads visible](docs/hardware/xiao-back.jpg)](docs/hardware/xiao-back.jpg) | [![PCBite probes positioned above the wired XIAO](docs/hardware/probe-setup.jpg)](docs/hardware/probe-setup.jpg) | [![Probe tips resting against the gold debug pads](docs/hardware/probe-contacts.jpg)](docs/hardware/probe-contacts.jpg) |

## Verification

Revision 0004 compiles with Seeed nRF52 Boards 1.1.9 and 1.1.12. A host simulation exercised all 2,304 combinations of nine D-pad states and 256 button masks, including releases and held inputs. These checks cover the sketch logic. Radio traffic and physical wiring require a controller to verify.

The [Zephyr starter](docs/zephyr.md) remains a separate build experiment. Its [six-line program](src/main.c) returns immediately and sends no HID reports.
