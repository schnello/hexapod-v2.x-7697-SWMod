# Hexapod 7697 – SWMod

A six-legged walking robot with 18 servos, controlled from the phone's browser. It runs on a
LinkIt 7697 with a firmware that computes an insect-like gait in real time, and has a reinforced,
3D-printed frame.

<a href="https://schnello.github.io/hexapod-v2.x-7697-SWMod/video/hexapod-demo.mp4"><img src="docs/video/hexapod-demo.jpg" width="640" alt="Demo video: the hexapod tilts and turns its body"></a>

**[Watch the demo video](https://schnello.github.io/hexapod-v2.x-7697-SWMod/video/hexapod-demo.mp4)** (48 s, 9 MB): stand up, attack, turn, walk sideways, tilt, body height, lie down.

Based on [hexapod-v2-7697 by SmallpTsai](https://github.com/SmallpTsai/hexapod-v2-7697).

> [!CAUTION]
> **Build and use at your own risk**, without warranty or liability. The legs move by themselves after power on, and
> LiPo batteries can burn. Read the [disclaimer and safety notes](DISCLAIMER.md) first
> ([deutsche Fassung](DISCLAIMER.md#haftungsausschluss)).

## Frame v2

Two printed parts have been redesigned, because the original ones broke on my robot. The new versions are
**optional**: they are stronger and fit in place of the old ones, but the original parts still work. All other parts
stay the same.

| | Part | Print | Instead of | Changes |
|---|---|---|---|---|
| <img src="mechanism/files/body_bottom_v2.png" width="300" alt="Body bottom v2"> | [`body_bottom_v2.stl`](mechanism/body_bottom_v2.stl) | 1x | `body_bottom.stl` | Sloped ribs support the posts of all six leg mounts, the four corners are filled in, every leg mount has a through-hole, and one end has two loops instead of one |
| <img src="mechanism/files/thigh_bottom_v2.png" width="220" alt="Thigh bottom v2"> | [`thigh_bottom_v2.stl`](mechanism/thigh_bottom_v2.stl) | 6x | `thigh_bottom.stl` | Full-height end block instead of a wedge, with a vertical through-hole; rounded grooves in the side walls |

The outer dimensions are unchanged: 75.7 x 127.0 x 9.0 mm (body) and 33.8 x 20.0 x 16.0 mm (thigh).

> [!IMPORTANT]
> **Shorten the vertical screws at the two middle legs by about 2 mm** (left and right leg mount of the body bottom).
> At full length they touch the voltage converters (mini360). Check that there is a gap before you connect the battery.

The [parts list](mechanism/BOM.md) and the [leg assembly guide](mechanism/LEG.md) still show the old
versions of these two parts.

## Firmware

* **Joystick control**: forward and backward, curves, turning on the spot, walking sideways.
  More stick means faster.
* **Real-time gait**: wave gait when slow (5 legs on the ground), tetrapod gait when faster (4 legs).
  A tripod gait (3 legs) is available but switched off to protect the servos.
* **Slow stand-up** after power on from a stretched pose, **lie down** by button with the servos switched off.
* **Body height** adjustable from the remote, 10 mm down to 25 mm up, also while walking.
* **Look**: tilt and turn the body with the joystick while the feet stay on the ground.
* **Battery monitor** (optional, needs [three additional parts](electronics/README.md#battery-monitor-optional), off by
  default): shows the voltage, warns and lies down when the battery is empty. With the balance plug it watches both cells.
* **Gentle on the servos**: at least 4 legs on the ground, limited joint speed, no pulses near the end of the servo range.
  All movements are deliberately slower than in earlier versions, because the servos wore out too quickly.
* **Stops on connection loss** and does not walk on after reconnecting.
* **Calibration mode** for offset and scale of each servo, with slow moves and an overview of all offsets.
* **Servo test firmware** for checking new servos before they are built in.
* **Update over Wi-Fi** in your own network, or by USB.
* **No external libraries**: the PCA9685 servo driver is built in.

<img src="software/files/remote_ui.png" width="260" alt="Web remote with pose buttons, joystick, body height buttons and sideways slider">

The web remote (demo view).

Dimensions, speeds and gait limits are set in
[`config.h`](software/hexapod7697/src/hexapod/config.h).

## Hardware

| Part | Quantity | Purpose |
|---|---|---|
| LinkIt 7697 | 1 | Controller with Bluetooth LE |
| PCA9685 | 2 | PWM for the servos |
| Servo, MG92B size | 18 | 3 per leg: body, thigh, foot |
| mini360 DC-DC converter | 7 | 1 for the controller, 1 per leg |
| 2S LiPo battery (7.4 V) | 1 | Power supply |

> [!TIP]
> **Do not save on the servos.** They carry the whole robot and are its most stressed parts. Buy genuine, good quality
> servos from a trustworthy seller: cheap clones cause nothing but trouble.
> See the [parts list](mechanism/BOM.md#servo---mg92b) for the type used here.

> [!NOTE]
> **The LinkIt 7697 is hard to get** (as of December 2026): it is out of stock at the usual shops, only remaining
> stock is left, for example on eBay. The last board package is from 2018. Make sure you can get a board before you
> buy the other parts. The firmware does not run on other boards without porting. The board package can still be
> installed, see [Build and upload](software/README.md#build-and-upload).
>
> **A version for the ESP32 is in the works.** There is no release date yet, the current firmware needs the LinkIt 7697.

## Getting started

1. **Print** the parts from [`mechanism/`](mechanism/), with the original or the reinforced v2 version of the two parts above.
2. **Build the electronics** as described in [`electronics/`](electronics/).
3. **Flash the firmware**: see [Build and upload](software/README.md#build-and-upload).
4. **Test, mount and calibrate the servos**: follow the [step by step guide](software/CALIBRATION.md).
   Build one leg first and check it.
5. **Connect**: open the [web remote](https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/), tap
   "Connect" and select "Hexapod". Use Chrome or Edge, or the Bluefy app on iPhone and iPad.

After replacing a servo, reset its calibration first: the stored values belong to the old servo.

> [!IMPORTANT]
> **Updating a robot with an older firmware:** 0° is now 1500 µs for all servos. The stored calibration is deleted once
> at the first start, and the servo arms have to be mounted again. See the [guide](software/CALIBRATION.md).

## Documentation

* [Mechanism](mechanism/): printed parts, screws, assembly
* [Electronics](electronics/): schematics, boards, servo connections
* [Software](software/): firmware, controls, gait, updates, path tool
* [Calibration](software/CALIBRATION.md): test, mount and calibrate the servos step by step
* [Web remote](docs/remote/): supported browsers, safety functions
* [Disclaimer](DISCLAIMER.md): liability and safety notes (English and German)

## License

[GPL v3](LICENSE), without any warranty. See also the [disclaimer](DISCLAIMER.md).
