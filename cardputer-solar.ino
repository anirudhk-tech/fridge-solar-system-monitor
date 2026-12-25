#include "M5Cardputer.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "secrets.h"

Preferences prefs;
String accessToken;

void connect() {
    clearScreen();
    auto& d = M5Cardputer.Display;
    d.setRotation(1);
    d.setTextSize(2);
    d.setTextColor(WHITE);

    d.println("Connecting");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        d.print(".");
    }

    d.println();
    d.println();
    M5Cardputer.Display.setTextColor(GREEN);
    d.println("Connected!");

    d.println();
    d.println(WiFi.localIP());
}

bool refreshTokens() {
  WiFiClientSecure client;
  client.setCACert(ROOT_CA);
  HTTPClient http;
  if (!http.begin(client, "https://fleet-auth.prd.vn.cloud.tesla.com/oauth2/v3/token"))
    return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String body = String("grant_type=refresh_token&client_id=") + CLIENT_ID +
                "&refresh_token=" + prefs.getString("refresh", SEED_TOKEN);
  int code = http.POST(body);
  char err[128];
  int e = client.lastError(err, sizeof(err));
  Serial.printf("TLS %d: %s\n", e, err);
  Serial.printf("refresh: %d\n", code);

  JsonDocument doc;
  bool ok = code == 200 && !deserializeJson(doc, http.getString());
  if (ok) {
    accessToken = doc["access_token"].as<String>();
    prefs.putString("refresh", doc["refresh_token"].as<String>());
  }
  http.end();
  return ok;
}

void clearScreen() {
    auto& d = M5Cardputer.Display;
    d.fillScreen(BLACK);
    d.setCursor(0, 0);
}

void setupPrefs() {
    clearScreen();
    auto& d = M5Cardputer.Display;

    prefs.begin("tesla");
    if (prefs.getString("seed", "") != SEED_TOKEN) {
      prefs.putString("seed", SEED_TOKEN);
      prefs.putString("refresh", SEED_TOKEN);
    }

    if (refreshTokens()) {
        d.setTextColor(GREEN);
        d.println("Tokens OK.");
    } else {
        d.setTextColor(RED);
        d.println("Missing tokens.");
    }
}

void setup() {
    auto cfg = M5.config();
    Serial.begin(115200);
    M5Cardputer.begin();

    connect();
    delay(2);
    setupPrefs();
}

void loop() {
    M5Cardputer.update();
}
