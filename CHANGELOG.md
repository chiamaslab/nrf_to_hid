# SNES Gamepad 002 changelog

Dates follow the saved Arduino sketches. Both versions use the Bluetooth name **SNES Gamepad 002**.

## 0004 · February 5, 2025

[Current sketch](SNES_Gamepad/SNES_Gamepad.ino)

- Read GPIO registers through the board’s Arduino pin map.
- Send a HID report only when the D-pad direction or button mask changes, including the return to neutral.
- Add a disconnected timeout measured from the start of advertising at boot. After one minute, the next disconnected check requests System OFF.
- Refresh the ten-minute connected timer from the eight regular buttons. D-pad activity alone no longer resets it.

## 003 · January 30, 2025

[Open the continuous-reporting sketch](https://github.com/chiamaslab/nrf_to_hid/blob/6d1c83946867c5d62152a8621725d60b5ff64cde/SNES_Gamepad/SNES_Gamepad.ino)

- Read the same four D-pad inputs and eight buttons with `digitalRead()`.
- Submit a HID report on every connected pass through the loop, even if the controls haven’t changed. The 20 ms delay was already disabled in this saved copy.
- Reset the ten-minute inactivity timer for either D-pad or button activity. D10 handles manual sleep and wake.

## Recovery notes

The latest saved revision is the best match for the installed firmware. The January 22 power photo predates both versions. No saved upload log ties a specific binary to the controller.

Both public copies omit personal details. The manufacturer field reads `DIY`. With Seeed nRF52 Boards 1.1.9, those three text bytes were the only difference between the original and public 0004 firmware images.
