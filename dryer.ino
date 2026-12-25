const float DRYER_WATTS = 1000;
const float WASHING_MACHINE_WATTS = 1000;
const float RUN_NOW = -2;

int minuteOfDay(const char* timestamp) {
  String s = timestamp;
  return s.substring(11, 13).toInt() * 60 + s.substring(14, 16).toInt();
}

float minutesUntil(float targetW) {
  JsonDocument doc;
  if (!fetchSite("calendar_history?kind=power&period=day&time_zone=America%2FChicago", doc))
    return -1;

  JsonArray s = doc["response"]["time_series"];
  int end = (int)s.size() - 1;
  if (end < 12) return -1;

  float older = 0, recent = 0;
  for (int i = 0; i < 6; i++) {
    older  += s[end - 12 + i]["solar_power"].as<float>() / 6;
    recent += s[end - 6 + i]["solar_power"].as<float>() / 6;
  }

  float rate = (recent - older) / 30;
  if (rate <= 0) return -1;

  float minutes = (targetW - recent) / rate;
  return max(minutes, 0.0f);
}

float minutesToRun(float solarW, float targetW) {
  return solarW >= targetW ? RUN_NOW : minutesUntil(targetW);
}

void showDryerAdvice() {
  auto& d = M5Cardputer.Display;
  clearScreen();

  JsonDocument doc;
  if (!fetchSite("live_status", doc)) {
    d.setTextColor(RED);
    d.println("UNABLE TO READ SOLAR.");
    return;
  }

  float solarW = doc["response"]["solar_power"];
  float loadW = doc["response"]["load_power"];
  float washerTargetW = loadW + WASHING_MACHINE_WATTS;
  float dryerTargetW = washerTargetW + DRYER_WATTS;

  float washerMinutes = minutesToRun(solarW, washerTargetW);
  float dryerMinutes = minutesToRun(solarW, dryerTargetW);

  showRow(0, "RUN WASHER", washerMinutes);
  showRow(68, "RUN DRYER", dryerMinutes);
  resetTextStyle();
}
