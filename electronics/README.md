# Electronics

> Build and use at your own risk. LiPo batteries and wrong voltages can cause fire: see the
> [disclaimer and safety notes](../DISCLAIMER.md).

## Connection Diagram

![connections](files/connections.jpg)

## Bill of Materials (BOM)

### PCB

Name | Thumbnail | Required | Note |
-------- | --------- | -------- | ---- | 
main | ![main](files/main_pcb_s.jpg) | 1 |
sub | ![sub](files/sub_pcb_s.jpg) | 2 | there is a difference (SJ1) between<br>the 2 PCB, refer to below

### Components

Name | Thumbnail | Required | Note |
-------- | --------- | -------- | ---- | 
[Linkit 7697](https://labs.mediatek.com/zh-tw/platform/linkit-7697) | <img width=200 src='https://labs.mediatek.com/images/img_hdk_7697.png'/> | 1 |
[mini360 DC-DC](https://www.aliexpress.com/w/wholesale-mini360-dc-dc.html) Buck voltage regulator | ![](files/mini360.png) | 7 | adjust to 5V before connecting anything, see [Power](#power)
[PCA9685](https://cdn-shop.adafruit.com/datasheets/PCA9685.pdf) (TSSOP28)| ![](files/pca9865.png) | 2 | TSSOP28 |
Resistor: 220 ohm (0805) | | 18 | SMD |
Resistor: 10K ohm (0805) | | 12 | SMD |
Resistor: 470 ohm (0805) | | 1 | SMD |
LED: green or any color (0805) | | 1 | SMD |
Capacitor: 10 uF (0805) | | 2 | SMD |
14 pin 2.54mm female header | | 4 |
4 pin 2.54mm female header | | 2 |
6 pin 2.54mm female header | | 2 |
4 pin 2.54mm 90 degress male header | | 2 |
6 pin 2.54mm 90 degress male header | | 2 |
4 pin 2.54mm male header | | 2 |
3 pin 2.54mm male header (black) | | 6 |
3 pin 2.54mm male header (yellow) | | 6 |
3 pin 2.54mm male header (red) | | 6 |
2 pin 2.54mm male header | | 1 |
Jumper 2.54mm | | 1 |

## PCB detail


##### Software 

Please use **Eagle 7.7** software to open schematic files (main.sch/main.brd and sub.sch/sub.brd)

Eagle 7.7 can be found at http://eagle.autodesk.com/eagle/software-versions/1

    Note.
    7.7 is an old and free version of Eagle. 
    Latest Eagle is not free anymore unless you are students

##### Manufacture

There are a lot of online service that can manufacture PCB/PCBA for you (just google `PCB/PCBA`).

Seeed (https://www.seeedstudio.io/fusion_pcb.html) is one of them.

They also provide instructions of generating necessary Gerber files at http://support.seeedstudio.com/knowledgebase/articles/1176532-how-to-generate-gerber-file.


### Main

`main.brd`/`main.sch`

##### Schematic

![main_sch](files/main_sch.png)

    Note.
    `MP2307` refer to mini360 DC-DC converter

##### Layout

![main_brd](files/main_brd.png)

##### PCB

![main_pcb](files/main_pcb_l.jpg)


### Sub (x2)

`sub.brd`/`sub.sch`

> There is 1 difference between left and right PCB. The SJ1 of right PCB is left open, but `SJ1` of left PCB should be **closed**. (This is i2c address setting of PCA9685: right 0x40, left 0x41)

##### Schematic

![sub_sch](files/sub_sch.png)

    Note.
    `MP2307` refer to mini360 DC-DC converter

##### Layout

![sub_brd](files/sub_brd.png)

##### PCB

![sub_pcb](files/sub_pcb_l.jpg)

## Power

* The seventh converter on the main PCB supplies the LinkIt 7697 and the logic of the PCA9685 through the jumper
  **JP9**. Adjust it to 5.0 V and check it at JP9 before you plug in the LinkIt.
* **Remove JP9 when the LinkIt is connected by USB**, otherwise the USB port and the converter are connected to each other.
* The six other converters supply one leg each. The manufacturer specifies 5.0 to 6.6 V for the
  [MG92B](https://www.towerpro.com.tw/product/mg92b/), so 5 V is the lower end. About 5.5 V without load were measured
  on the servo supply of this robot. The LinkIt must not get more than 5 V.
* Plug and unplug servos only with the power off.
* The outputs of the PCA9685 are always enabled in hardware (/OE is pulled to GND). Only the firmware can switch the
  servos off, which it does after "Lie down / Up".

## Battery monitor (optional)

The hexapod works without it. With these parts the firmware can show the battery voltage and lie down when the battery is
empty, see [software](../software/README.md#battery-monitor). For a LiPo with **2 cells** (8.4 V) only.

> The version with the balance plug (below, 3 x 10K instead of 33K, without capacitors) runs on one robot and shows both
> cells. Not tested yet: the version in the picture, the warning and the lying down with an empty battery.

Name | Required | Note |
---- | -------- | ---- |
Resistor 33K ohm, 1/4 W | 1 | IN+ of the converter on the main PCB to A0 |
Resistor 10K ohm, 1/4 W | 1 | A0 to GND |
Capacitor 100 nF, ceramic | 1 | parallel to the 10K resistor |
5 pin 2.54mm male header | 1 | plug for JP11, only the pins 10 (A0) and 14 (GND) are used |
Wire, heat shrink tube | | |

![battery monitor](files/battery_monitor.png)

* The input measures up to 2.5 V. At 8.4 V the divider gives 1.95 V. It takes about 0.2 mA from the battery.
* Solder the 33K resistor directly to IN+, the wire comes after it. So a short circuit of the wire is harmless.
* Work only with the battery unplugged, insulate everything with heat shrink tube.
* **Before you plug in the LinkIt**: battery on, measure A0 against GND. Slightly below 2 V is right. Above 2.5 V do not
  plug it in.
* The monitor is off by default. Switch it on and adjust it in the setting mode.
* Instead of 33K three 10K resistors in series are possible. Then the shown voltage has to be adjusted by about -7 %.

### Single cells by the balance plug

With a second divider the firmware also watches the two cells. Take both voltages from the 3 pin balance plug, not from IN+:

Balance plug | Resistor at the plug | JP11 | Resistor to GND (pin 14)
------------ | -------------------- | ---- | ------------------------
plus | 33K (or 3 x 10K in series) | pin 10 (A0) | 10K, capacitor 100 nF parallel
middle | 10K | pin 11 (A1) | 10K, capacitor 100 nF parallel
minus | **do not connect** | |

* **Leave the minus pin of the balance plug open.** GND comes from the main plug. Otherwise the current of all servos can
  flow through the thin balance wire when the main plug has a bad contact or is being unplugged: fire hazard.
* Measure the plug first, do not trust the colors: plus to middle about 4 V, plus to minus about 8 V.
* The balance wires have no fuse. Put the resistors directly at the plug, before the wires, and insulate them.
* Plug in the main plug first, then the balance plug. Unplug the other way round.
* **Before you plug in the LinkIt**: measure A0 and A1 against GND. Both are about 2 V, never above 2.5 V.

## Servo Connection

Each leg of hexapod has 3 servos (body, thigh, foot), refer to below diagram for correct connection

![leg](files/leg.png)

![servo_conn](files/servo_conn.jpg)


