# Web remote

**https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/**

It runs in the browser and connects to the hexapod by Bluetooth, there is nothing to install.

1. Switch on the hexapod, open the page, tap **Connect** and select "Hexapod".
2. Optional: **Add to Home screen** in the browser menu. Then it starts like an app, also offline.

| Device | Browser |
|---|---|
| Android | Chrome, Edge, Opera, Samsung Internet |
| iPhone / iPad | **Bluefy** app (Safari and Chrome do not support Web Bluetooth there) |
| Windows / macOS / Linux / ChromeOS | Chrome or Edge |

Firefox does not support Web Bluetooth. **Demo view without robot** shows the layout without sending anything.

All buttons are explained in [controls](../../software/README.md#controls), the setting mode in the
[servo guide](../../software/CALIBRATION.md).

## Safety

> Use at your own risk: see the [disclaimer and safety notes](../../DISCLAIMER.md).

* The legs move by themselves after power on, even without a connection.
* The connection has no password: anyone nearby can connect while nobody else is connected.
* The hexapod stops when you release the controls, switch the app, lock the screen or lose the connection.
  `Attack` is always played to the end.
