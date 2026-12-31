# nRF to HID · SNES Gamepad 002

<img align="right" width="23%" src="docs/snes-gamepad.jpg" alt="SNES-style controller with an exposed circuit board, soldered jumpers and radio waves">

I put a **Seeed Studio XIAO nRF52840** inside an SNES controller to turn it into a Bluetooth Low Energy gamepad.

The Arduino sketch reads the D-pad and eight buttons. Press up and right together and the host gets one diagonal direction. Hold it there and the sketch waits for a change before sending another HID report.

[**Arduino sketch**](SNES_Gamepad/SNES_Gamepad.ino) · [Wiring](#wiring) · [Build](#build-the-gamepad) · [Bench photos](#power-test) · [Changelog](CHANGELOG.md)

<br clear="right">

## Wiring

Hold the XIAO **component side up, with USB-C at the top**. [Revision 0004](SNES_Gamepad/SNES_Gamepad.ino) reads the individual switch contacts directly. Connect one side of each normally open switch to **GND** and the other to its own input. The internal pull-up keeps the input high until the switch closes.

[![SNES button wiring, component side up. Each switch closes to ground. The enlarged MIC1 footprint shows the pads for HID buttons 7 and 8.](docs/hardware/snes-wiring.svg)](docs/hardware/snes-wiring.svg)

| Controller input | Arduino pins in order | HID output |
| --- | --- | --- |
| D-pad, up / right / down / left | D5, D1, D3, D2 | Eight directions plus center |
| Buttons 1 through 6 | D0, D4, D6, D7, D8, D9 | Bits 0 through 5 |
| Buttons 7 and 8 | 19, 20 | Bits 6 and 7 |
| Sleep and wake | D10 | Local control only |

The sketch uses HID numbers 1–8. The photos don’t show how A, B, X, Y, L, R, Start and Select map to those numbers. To check a finished controller, open a gamepad tester and press each button in turn.

### Finding buttons 7 and 8

On the standard XIAO nRF52840, look just below D7 for the six pads of the unpopulated **MIC1** microphone footprint. In the [wiring photo](docs/hardware/xiao-wiring.jpg), USB-C points left. Rotate the photo clockwise a quarter turn to match the diagram.

| HID button | Arduino pin | nRF52840 signal | MIC1 pad with USB-C up | Apparent wire color |
| --- | --- | --- | --- | --- |
| 7 | 19 | P1.10 · MIC_PWR | 1 · bottom right | Blue |
| 8 | 20 | P1.00 · PDM_CLK | 2 · middle right | Green |

The diagram pairs [Seeed’s v1.1 PCB layout (KiCad ZIP)](https://files.seeedstudio.com/wiki/XIAO-BLE/Seeed-Studio-XIAO-nRF52840V1.1-KiCad-Project-260105.zip) with the [Arduino core 1.1.9 pin map](https://github.com/Seeed-Studio/Adafruit_nRF52_Arduino/blob/1.1.9/variants/Seeed_XIAO_nRF52840/variant.cpp#L32-L50). The NFC pads on the back use Arduino pins 30 and 31. **Disconnect USB and battery power before checking continuity.** The photo alone can’t confirm where the wires end.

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

## Sleep and wake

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
