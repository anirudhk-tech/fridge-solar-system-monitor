const char* AUTH_URL = "https://fleet-auth.prd.vn.cloud.tesla.com/oauth2/v3/token";
const char* SITES_URL = "https://fleet-api.prd.na.vn.cloud.tesla.com/api/1/energy_sites/";

Preferences prefs;
String accessToken;

bool refreshTokens() {
  WiFiClientSecure client;
  client.setCACert(ROOT_CA);
  HTTPClient http;
  if (!http.begin(client, AUTH_URL)) return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String body = String("grant_type=refresh_token&client_id=") + CLIENT_ID +
                "&refresh_token=" + prefs.getString("refresh", SEED_TOKEN);
  int code = http.POST(body);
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

bool setupTokens() {
  prefs.begin("tesla");

  // A new SEED_TOKEN in secrets.h replaces the stored refresh token.
  if (prefs.getString("seed", "") != SEED_TOKEN) {
    prefs.putString("seed", SEED_TOKEN);
    prefs.putString("refresh", SEED_TOKEN);
  }
  return refreshTokens();
}

// GETs /energy_sites/<SITE_ID>/<path> into doc.
bool fetchSite(const String& path, JsonDocument& doc) {
  if (accessToken.isEmpty() && !refreshTokens()) return false;

  // The second attempt only happens after a 401.
  for (int attempt = 0; attempt < 2; attempt++) {
    WiFiClientSecure client;
    client.setCACert(ROOT_CA);
    HTTPClient http;
    if (!http.begin(client, String(SITES_URL) + SITE_ID + "/" + path))
      return false;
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
