#include <Arduino.h>
#include <LFlash.h>
#include <LWiFi.h>
#include <LHTTPUpdate.h>

extern "C" {
#include <hal_wdt.h>
}

#include "wifi_update.h"

namespace {
  const char* kSection = "HEXAPOD";
  const char* kKeySsid = "WIFISSID";
  const char* kKeyPass = "WIFIPASS";
  const char* kKeyUrl = "OTAURL";
  const char* kKeyRequest = "OTAREQ";

  const int kMaxValue = 128;    // bytes including the terminating zero
  const int kConnectTries = 3;

  String load(const char* key) {
    char buf[kMaxValue + 1] = {0};
    uint32_t size = kMaxValue;
    if (LFlash.read(kSection, key, (uint8_t*)buf, &size) != LFLASH_OK)
      return "";
    buf[kMaxValue] = 0;
    return String(buf);
  }

  bool save(const char* key, const String& value) {
    if ((int)value.length() >= kMaxValue)
      return false;
    return LFlash.write(kSection, key, LFLASH_RAW_DATA,
      (const uint8_t*)value.c_str(), value.length() + 1) == LFLASH_OK;
  }

  void restart(void) {
    Serial.flush();
    delay(100);
    hal_wdt_software_reset();
  }

  // returns only if the update failed
  void download(void) {
    const String ssid = load(kKeySsid);
    const String pass = load(kKeyPass);
    const String url = load(kKeyUrl);

    int status = WL_IDLE_STATUS;
    for (int i = 0; i < kConnectTries && status != WL_CONNECTED; i++) {
      Serial.println("Update: connecting to Wi-Fi...");
      status = pass.length() ? WiFi.begin(ssid.c_str(), pass.c_str())
                             : WiFi.begin(ssid.c_str());
    }
    if (status != WL_CONNECTED) {
      Serial.println("Update: no Wi-Fi connection");
      return;
    }

    Serial.println("Update: downloading...");
    LHTTPUpdate updater;
    updater.rebootOnUpdate(true);
    updater.update(url);
    Serial.print("Update failed: ");
    Serial.println(updater.getLastErrorString());
  }

  void command(const String& line) {
    const int space = line.indexOf(' ');
    const String name = space < 0 ? line : line.substring(0, space);
    const String value = space < 0 ? String("") : line.substring(space + 1);
    bool ok = false;

    if (name == "show") {
      Serial.println("ssid " + load(kKeySsid));
      Serial.println(load(kKeyPass).length() ? "pass (set)" : "pass (empty)");
      Serial.println("url " + load(kKeyUrl));
      return;
    }
    if (name == "ssid")
      ok = save(kKeySsid, value);
    else if (name == "pass")
      ok = save(kKeyPass, value);
    else if (name == "url")
      ok = value.startsWith("http://") && save(kKeyUrl, value);
    else {
      Serial.println("commands: ssid, pass, url, show");
      return;
    }
    // the value is not repeated, it may be the password
    Serial.println(name + (ok ? " saved" : " NOT saved"));
  }
}

void wifi_update_boot(void) {
  if (load(kKeyRequest) != "1")
    return;

  // clear the request first: a failed update must not repeat forever.
  // If it can not be cleared, start normally.
  if (!save(kKeyRequest, "0"))
    return;

  digitalWrite(LED_BUILTIN, HIGH);
  download();

  // failed: blink fast, then start the old firmware without Wi-Fi
  for (int i = 0; i < 30; i++) {
    digitalWrite(LED_BUILTIN, i % 2 ? HIGH : LOW);
    delay(100);
  }
  restart();
}

bool wifi_update_configured(void) {
  return load(kKeySsid).length() && load(kKeyUrl).length();
}

bool wifi_update_request(void) {
  if (!wifi_update_configured())
    return false;
  if (!save(kKeyRequest, "1"))
    return false;
  restart();
  return true;
}

void wifi_update_serial(void) {
  static String line;
  while (Serial.available()) {
    const char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (line.length())
        command(line);
      line = "";
    }
    else if ((int)line.length() < kMaxValue + 8) {
      line += c;
    }
  }
}
