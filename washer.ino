const float WASHING_MACHINE_WATTS = 1000;
const float POWERWALL_CAPACITY_WH = 13500;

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

void showWasherStatus(float solarW, float targetW) {
  if (solarW >= targetW) {
    showRunNow();
    return;
  }

  float minutes = minutesUntil(targetW);
  if (minutes < 0) {
    showMessage("WAIT", "", WHITE);
    return;
  }

  struct tm t;
  if (!getLocalTime(&t)) {
    showMessage("UNABLE TO", "READ TIME", WHITE);
    return;
  }

  time_t eta = time(nullptr) + (time_t)(minutes * 60);
  localtime_r(&eta, &t);
  showRunAt(t);
}

void showWasherAdvice() {
  clearScreen();

  JsonDocument doc;
  if (!fetchSite("live_status", doc)) {
    showMessage("UNABLE TO", "READ SOLAR.", RED);
    return;
  }

  float solarW = doc["response"]["solar_power"];
  float loadW = doc["response"]["load_power"];
  float chargePct = doc["response"]["percentage_charged"];
  Serial.printf("solar_power=%.0f load_power=%.0f percentage_charged=%.1f\n",
                solarW, loadW, chargePct);
  float powerwallWh = max(0.0f, chargePct - 30) / 100 * POWERWALL_CAPACITY_WH;
  float targetW = loadW + WASHING_MACHINE_WATTS - powerwallWh;

  showWasherStatus(solarW, targetW);
  drawFree(solarW + powerwallWh - loadW);
}
