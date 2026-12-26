const float WASHING_MACHINE_WATTS = 1000;
const float POWERWALL_CAPACITY_WH = 13500;
const float MAX_WAIT_MINUTES = 4 * 60;

int minuteOfDay(const char* timestamp) {
  String s = timestamp;
  return s.substring(11, 13).toInt() * 60 + s.substring(14, 16).toInt();
}

MinutesUntilResponse minutesUntil(float targetW) {
  JsonDocument doc;
  if (!fetchSite("calendar_history?kind=power&period=day&time_zone=America%2FChicago", doc)) {
      return {MinutesUntilMessage::APINotReacable, 0};
  }

  JsonArray s = doc["response"]["time_series"];
  int end = (int)s.size() - 1;
  if (end < 12) {
    Serial.printf("minutesUntil: end=%d, not enough history\n", end);
    return {MinutesUntilMessage::InsufficientHistroy, 0};
  }

  float older = 0, recent = 0;
  for (int i = 0; i < 6; i++) {
    older  += s[end - 12 + i]["solar_power"].as<float>() / 6;
    recent += s[end - 6 + i]["solar_power"].as<float>() / 6;
  }

  float rate = (recent - older) / 30;
  float minutes;

  if (rate > 0) {
      minutes = max((targetW - recent) / rate, 0.0f);
  } else {
      return {MinutesUntilMessage::NoSolar, 0};
  }

  Serial.printf("minutesUntil: end=%d older=%.0f recent=%.0f rate=%.2f targetW=%.0f minutes=%.1f\n",
                end, older, recent, rate, targetW, minutes);
  return {MinutesUntilMessage::Ok, minutes};
}

void showWasherStatus(float solarW, float targetW) {
  if (solarW >= targetW) {
    showRunNow();
    return;
  }

  MinutesUntilResponse response = minutesUntil(targetW);
  switch (response.code) {
    case MinutesUntilMessage::APINotReacable:
      showApiError();
      return;
    case MinutesUntilMessage::InsufficientHistroy:
      showNoHistory();
      return;
    case MinutesUntilMessage::NoSolar:
      if (solarW < 100) {
        showNightTime();
      } else {
        showLowProduction();
      }
      return;
    case MinutesUntilMessage::Ok:
      break;
  }

  struct tm t;
  if (!getLocalTime(&t)) {
    showMessage("UNABLE TO", "READ TIME", WHITE);
    return;
  }

  time_t eta = time(nullptr) + (time_t)(response.minutes * 60);
  int today = t.tm_yday;
  localtime_r(&eta, &t);
  if (response.minutes > MAX_WAIT_MINUTES) {
    showRunOnGrid(t, t.tm_yday == today);
    return;
  }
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
