# Disclaimer

[Deutsche Fassung unten](#haftungsausschluss)

This is a private hobby project, not a product. It is published so that others can learn from it and build their own.

**You build, change and operate everything here at your own risk.**

* **No warranty.** Software, printed parts, circuit boards, drawings, measured values and instructions are provided
  "as is", without warranty of any kind, in particular not for correctness, completeness, safety or fitness for a
  particular purpose. Sections 15 to 17 of the [GPL v3](LICENSE) apply.
* **No liability.** As far as the law permits, the authors and contributors are not liable for any damage that results
  from using this project or from being unable to use it. This includes injuries, fire, damaged servos, batteries,
  boards or other property, and lost data. Liability that cannot be excluded by law, for example for intent, remains.
* **Not tested or certified.** The robot has no safety approval and no conformity assessment. Parts of the firmware
  have only been tested in a simulation on a PC. The current state is in the [README](README.md).
* **No support obligation.** There is no right to updates, bug fixes or answers.

## Safety

* **It moves on its own.** All legs move right after power on, the first move is fast. Keep fingers, hair, cables and
  faces away. Put the robot on the floor, not on a table.
* **LiPo batteries can burn or explode** if they are short-circuited, damaged, overcharged or deeply discharged.
  Without the optional battery monitor the firmware does not watch the battery. With it, it only sees the total
  voltage (the single cells only if the balance plug is connected, too), and it cannot switch the battery off: always unplug the battery after use. Charge only with a suitable charger and never unattended.
* **Check the voltages** with a multimeter before you connect the controller and the servos.
  Plug and unplug servos only with the power off.
* **Servos can overheat** when they are blocked or overloaded. If a servo hums or gets hot, switch off.
* **The Bluetooth connection has no password.** Anyone nearby can connect while nobody else is connected.
  The Wi-Fi update is not encrypted or signed: use it only in your own network.
* **Not a toy.** Not suitable for children, except under the supervision of an adult who knows these risks.
* Do not use it where a failure could injure someone or cause damage.

## Third parties

This project is not connected with MediaTek, TowerPro, Adafruit or other manufacturers. Names and trademarks belong to
their owners and are only used to describe the parts. The authors are not responsible for the content of linked pages.

---

# Haftungsausschluss

Dies ist ein privates Hobbyprojekt und kein Produkt. Es ist veröffentlicht, damit andere daraus lernen und selbst etwas
bauen können.

**Nachbau, Änderung und Betrieb erfolgen auf eigene Gefahr.**

* **Keine Gewährleistung.** Software, Druckteile, Platinen, Zeichnungen, Messwerte und Anleitungen werden so
  bereitgestellt, wie sie sind, ohne jede Gewähr, insbesondere nicht für Richtigkeit, Vollständigkeit, Sicherheit oder
  Eignung für einen bestimmten Zweck. Es gelten die Abschnitte 15 bis 17 der [GPL v3](LICENSE).
* **Keine Haftung.** Soweit gesetzlich zulässig, haften die Autoren und Mitwirkenden nicht für Schäden, die aus der
  Nutzung dieses Projekts oder daraus entstehen, dass es sich nicht nutzen lässt. Das umfasst Verletzungen, Brand,
  beschädigte Servos, Akkus, Platinen oder andere Sachen und Datenverlust. Eine Haftung, die gesetzlich nicht
  ausgeschlossen werden kann, etwa für Vorsatz, bleibt bestehen.
* **Nicht geprüft oder zertifiziert.** Der Roboter hat keine Sicherheitsprüfung und keine Konformitätsbewertung. Teile
  der Firmware sind nur in einer Simulation am PC getestet. Der aktuelle Stand steht im [README](README.md).
* **Kein Anspruch auf Unterstützung.** Es besteht kein Anspruch auf Updates, Fehlerbehebung oder Antworten.

## Sicherheit

* **Er bewegt sich von selbst.** Direkt nach dem Einschalten bewegen sich alle Beine, die erste Bewegung ist schnell.
  Finger, Haare, Kabel und Gesicht fernhalten. Den Roboter auf den Boden stellen, nicht auf einen Tisch.
* **LiPo-Akkus können brennen oder explodieren**, wenn sie kurzgeschlossen, beschädigt, überladen oder tiefentladen
  werden. Ohne die optionale Batterieüberwachung achtet die Firmware nicht auf den Akku. Mit ihr sieht sie nur die
  Gesamtspannung (die einzelnen Zellen nur, wenn auch der Balancer-Stecker angeschlossen ist), und sie kann den Akku nicht abschalten: Akku nach Gebrauch immer abstecken. Nur mit einem geeigneten Ladegerät und nie unbeaufsichtigt laden.
* **Spannungen mit dem Multimeter prüfen**, bevor Controller und Servos angeschlossen werden.
  Servos nur stromlos an- und abstecken.
* **Servos können überhitzen**, wenn sie blockiert oder überlastet sind. Brummt ein Servo oder wird er heiß: ausschalten.
* **Die Bluetooth-Verbindung hat kein Passwort.** Jeder in der Nähe kann sich verbinden, solange niemand anderer
  verbunden ist. Das WLAN-Update ist weder verschlüsselt noch signiert: nur im eigenen Netz verwenden.
* **Kein Spielzeug.** Nicht für Kinder geeignet, außer unter Aufsicht eines Erwachsenen, der diese Gefahren kennt.
* Nicht dort einsetzen, wo ein Fehler jemanden verletzen oder Schaden anrichten könnte.

## Dritte

Dieses Projekt steht in keiner Verbindung zu MediaTek, TowerPro, Adafruit oder anderen Herstellern. Namen und Marken
gehören ihren Inhabern und dienen nur zur Beschreibung der Teile. Für Inhalte verlinkter Seiten sind die Autoren nicht
verantwortlich.
