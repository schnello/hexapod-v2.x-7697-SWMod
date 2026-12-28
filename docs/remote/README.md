# Hexapod Remote (Web Bluetooth app)

Replacement for MediaTek's **LinkIt Remote (LRemote)** app, which is no longer available.
The app runs in the phone's browser and speaks the LRemote BLE protocol (v4) directly, so it
works with any LRemote firmware – in normal mode as well as in calibration mode ("Hexapod (S)").
Like the original app, it loads the layout (buttons, switches, sliders, joystick, labels, colors)
from the robot.

With the current firmware, normal mode shows a **joystick** (forward/backward, steering), the
**"Sideways"** slider (returns to the center when released), the pose buttons (Pitch, Roll, Circle, Twist), **"Lie down / Up"**,
**"Lower" / "Higher"** (body height), **"Look"** (tilt and turn the body), **"Attack"** (gesture) and **"Wi-Fi update"** –
see [software/README.md](../../software/README.md#normal-mode-ui) for how to control the hexapod.
With the optional [battery monitor](../../electronics/README.md#battery-monitor-optional) switched on, the battery voltage
is shown at the top, in red when it is low.
Calibration mode shows the settings of the selected servo and an overview of all 18 offsets, see
[software/CALIBRATION.md](../../software/CALIBRATION.md).

## Usage

1. Open the page via **HTTPS**, e.g. with GitHub Pages:
   `https://<github-user>.github.io/<repo>/remote/`
   (GitHub → Settings → Pages → branch `master`, folder `/docs`).
2. Switch on the hexapod, tap **"Connect"** and select "Hexapod".
3. Optional: use **"Add to Home screen"** in the browser menu – the page then behaves like an
   app and also starts offline.

| Device | Browser |
|---|---|
| Android | Chrome, Edge, Opera, Samsung Internet |
| iPhone / iPad | **Bluefy** app (Safari/Chrome on iOS do not support Web Bluetooth) |
| Windows / macOS / Linux / ChromeOS | Chrome or Edge |

Firefox does not support Web Bluetooth.

To test locally, run `python3 -m http.server` in the folder `docs/remote` and open
`http://localhost:8000` (localhost counts as a secure context).
The button **"Demo view without robot"** shows the layout without
sending anything.

## Safety while driving

> Use at your own risk: see the [disclaimer and safety notes](../../DISCLAIMER.md).

* The legs move by themselves after power on, even without a connection.
* The connection has no password: anyone nearby can connect while nobody else is connected.

* When a finger is lifted, the gesture is cancelled, the app is switched or the screen is locked,
  a "button up" is sent immediately for every pressed button, so the robot stops.
  The joystick returns to the center when released.
* The screen stays on while connected (Wake Lock).
* If the connection is lost, the app automatically tries to reconnect 3 times.
  The firmware stops the hexapod while the connection is lost.

## Protocol (summary)

Service `3f60ab39-1710-4456-930c-7e9c9539917e`

| Characteristic | Content |
|---|---|
| `…1711…` | number of controls (int32) |
| `…1712…` | type per control (uint8: 1 label, 2 button, 3 round button, 4 switch, 5 slider, 6 joystick; a joystick at least 4 times as wide as high in grid cells is drawn as a slider that returns to the center, y is always 0) |
| `…1713…` / `…1714…` | grid rows / columns (int32) |
| `…1715…` | color per control (1 orange, 2 yellow, 3 blue, 4 green, 5 pink, 6 grey) |
| `…1716…` | frame per control: x, y, width, height (uint8) |
| `…1717…` | texts, separated by `\n` |
| `5d7a63ff-…` | config per control: 4 × int16 (slider: min, max, init) |
| `b5d2ff7b-…` | **write event**: `seq, index, event, 0, data_lo, data_hi` (event 1 = down, 2 = up, 3 = value; joystick value: x in the high byte, y in the low byte, -100..100) |
| `e4b1ddfe-…` | **label update (notify)**: `index, length, text\0`. A label with the text `#off:<hex>` is not shown, it lists the disabled controls (bit n = control n); they are greyed out and take no input. A label that starts with `LOW ` or `EMPTY` (battery) is shown in red. While a label reads `<button text> on` (`Look on`), this button is highlighted |
| `ae73266e-…` | protocol version (4) |
