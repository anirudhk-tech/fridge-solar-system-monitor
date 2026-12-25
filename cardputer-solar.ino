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

bool solar(const String& path, JsonDocument& doc) {
  if (accessToken.isEmpty() && !refreshTokens()) return false;

  for (int attempt = 0; attempt < 2; attempt++) {
    WiFiClientSecure client;
    client.setCACert(ROOT_CA);
    HTTPClient http;
    String url = String("https://fleet-api.prd.na.vn.cloud.tesla.com/api/1/energy_sites/")
                 + SITE_ID + "/" + path;
    if (!http.begin(client, url)) return false;
    http.addHeader("Authorization", "Bearer " + accessToken);
    int code = http.GET();
    Serial.printf("%s: %d\n", path.c_str(), code);

    if (code == 401 && attempt == 0) {
      http.end();
      if (!refreshTokens()) return false;
      continue;
    }
    bool ok = code == 200 && !deserializeJson(doc, http.getString());
    http.end();
    return ok;
  }
  return false;
}

int minuteOfDay(const char* ts) {
  String s = ts;
  return s.substring(11, 13).toInt() * 60 + s.substring(14, 16).toInt();
}

float minutesUntil(float targetW) {
  JsonDocument doc;
  if (!solar("calendar_history?kind=power&period=day&time_zone=America%2FChicago", doc))
    return -1;

  JsonArray s = doc["response"]["time_series"];
  int n = s.size();
  if (n < 2) return -1;

  float w1 = s[n - 2]["solar_power"];
  float w2 = s[n - 1]["solar_power"];
  int dt = minuteOfDay(s[n - 1]["timestamp"] | "") -
           minuteOfDay(s[n - 2]["timestamp"] | "");
  if (dt <= 0 || w1 == w2) return -1;

  float m = (targetW - w2) / ((w2 - w1) / dt);
  return m >= 0 ? m : -1;
}

void printStats() {
    clearScreen();
    auto& d = M5Cardputer.Display;
    JsonDocument doc;
    float total_watts;
    float total_load;

    if (solar("live_status", doc)) {
      total_watts = doc["response"]["solar_power"];
      total_load = doc["response"]["load_power"];

      float target = 5500 + total_load;

      if (total_watts >= target) {
        d.setTextColor(GREEN);
        d.println("RUN DRYER NOW");
      } else {
        float m = minutesUntil(target);
        struct tm t;

        if (m < 0) {
            d.println("WAIT");
        } else if (!getLocalTime(&t)) {
            d.println("UNABLE TO READ TIME");
        } else {
            time_t eta = time(nullptr) + (time_t)(m * 60);
            localtime_r(&eta, &t);
            char buf[12];
            strftime(buf, sizeof(buf), "%I:%M %p", &t);
            d.printf("RUN DRYER AT: %s\n", buf);
        }
      }
    } else {
        d.setTextColor(RED);
        d.println("UNABLE TO READ SOLAR.");
    }
}

void setup() {
    auto cfg = M5.config();
    Serial.begin(115200);
    M5Cardputer.begin();

    connect();
    configTzTime("CST6CDT,M3.2.0,M11.1.0", "pool.ntp.org");
    delay(2000);
    setupPrefs();
    delay(2000);
    printStats();
}

void loop() {
    M5Cardputer.update();
}
