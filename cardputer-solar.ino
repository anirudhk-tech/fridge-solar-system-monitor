#include "M5Cardputer.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "secrets.h"

enum class MinutesUntilMessage {
  APINotReacable,
  InsufficientHistroy,
  NoSolar,
  Ok
};

struct MinutesUntilResponse {
  MinutesUntilMessage code;
  float minutes;
};

const unsigned long REFRESH_MS = 10UL * 60 * 1000;  // 5 min

void setup() {
  Serial.begin(115200);
  M5Cardputer.begin();

  connectWifi();
  configTzTime("CST6CDT,M3.2.0,M11.1.0", "pool.ntp.org");
  delay(2000);
  showTokenStatus();
  delay(2000);
  showWasherAdvice();
}

void loop() {
  M5Cardputer.update();

  static unsigned long last = 0;
  if (millis() - last >= REFRESH_MS) {
    last = millis();
    showWasherAdvice();
  }
}
