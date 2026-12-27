#pragma once

//
// Firmware update over Wi-Fi.
//
// Wi-Fi is never used together with Bluetooth: the button in the remote
// (normal and setting mode) only stores a request and restarts. The next start then connects to
// Wi-Fi, downloads the update package and restarts again; the boot loader
// checks the package and installs it.
//
// SSID, password and URL are entered once on the serial port (setting mode)
// and stored in the flash of the board, not in the source or firmware file:
//   ssid <name>
//   pass <password>
//   url http://<ip>:<port>/<file>
//   show
//

// call at the start of setup(), after LFlash.begin(): does the update if one was requested
void wifi_update_boot(void);

// true if ssid and url are stored
bool wifi_update_configured(void);

// store the request and restart; returns false if ssid or url is missing
bool wifi_update_request(void);

// handle the commands above, call regularly in the setting mode
void wifi_update_serial(void);
