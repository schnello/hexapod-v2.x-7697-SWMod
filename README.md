# Hexapod 7697 – SWMod

A six-legged walking robot with 18 servos and a 3D-printed frame, controlled from the phone's browser.
The controller is a LinkIt 7697.

<a href="https://schnello.github.io/hexapod-v2.x-7697-SWMod/video/hexapod-demo.mp4"><img src="docs/video/hexapod-demo.jpg" width="640" alt="Demo video: the hexapod tilts and turns its body"></a>

**[Watch the demo video](https://schnello.github.io/hexapod-v2.x-7697-SWMod/video/hexapod-demo.mp4)** (48 s, 9 MB)

Based on [hexapod-v2-7697 by SmallpTsai](https://github.com/SmallpTsai/hexapod-v2-7697).

> [!CAUTION]
> **Build and use at your own risk**, without warranty or liability. The legs move by themselves after power on, and
> LiPo batteries can burn. Read the [disclaimer and safety notes](DISCLAIMER.md) first
> ([deutsche Fassung](DISCLAIMER.md#haftungsausschluss)).

## What it can do

* Walk forward, backward, sideways and in curves, turn on the spot
* Stand up and lie down, change the body height, tilt and turn the body, four poses, attack gesture
* Stop by itself when the connection is lost
* Firmware update by USB or Wi-Fi
* Optional: [battery monitor](electronics/README.md#battery-monitor-optional)

<img src="software/files/remote_ui.png" width="260" alt="Web remote with pose buttons, joystick, body height buttons and sideways slider">

## What you need

| Part | Quantity | Purpose |
|---|---|---|
| LinkIt 7697 | 1 | Controller with Bluetooth LE |
| Main PCB and sub PCB | 1 + 2 | see [electronics](electronics/) |
| Servo MG92B | 18 | 3 per leg: body, thigh, foot |
| mini360 DC-DC converter | 7 | 1 for the controller, 1 per leg |
| 2S LiPo battery (7.4 V) | 1 | Power supply |
| 3D-printed parts, screws | | see [parts list](mechanism/BOM.md) |

You also need a soldering iron (SMD parts), a multimeter, a LiPo charger and a 3D printer.

> [!IMPORTANT]
> **Get the LinkIt 7697 before you buy the other parts.** It is hard to find (as of December 2026), and the firmware
> does not run on other boards. A version for the ESP32 is in the works, there is no release date yet.

> [!TIP]
> Buy genuine servos from a trustworthy seller. They carry the whole robot, cheap clones cause nothing but trouble.

## Build it

1. **Print** the parts: [parts list](mechanism/BOM.md).
2. **Build the electronics** and set the voltages: [electronics](electronics/).
3. **Upload the firmware**: [build and upload](software/README.md#build-and-upload).
4. **Test the servos, assemble and calibrate one leg**, then the other five:
   [leg assembly](mechanism/LEG.md) and [servo guide](software/CALIBRATION.md).
5. **Drive**: open the [web remote](https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/), tap "Connect" and
   select "Hexapod". See [supported browsers](docs/remote/) and [controls](software/README.md#controls).

## License

[GPL v3](LICENSE), without any warranty. See also the [disclaimer](DISCLAIMER.md).
