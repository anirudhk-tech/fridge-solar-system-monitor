#include "M5Cardputer.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "secrets.h"

void connect() {
    auto& d = M5Cardputer.Display;
    d.setRotation(1);
    d.setTextSize(2);
    M5Cardputer.Display.setTextColor(GREEN);

    d.println("Connecting");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        d.print(".");
    }
    d.println();
    d.println("Connected!");
    d.println(WiFi.localIP());
}

void setup() {
    auto cfg = M5.config();
    Serial.begin(115200);
    M5Cardputer.begin();
    connect();
}

void loop() {
    M5Cardputer.update();
}
