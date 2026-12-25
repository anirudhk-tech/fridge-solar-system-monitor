const float DRYER_WATTS = 5500;

// Timestamps look like "YYYY-MM-DDTHH:MM..."
int minuteOfDay(const char* timestamp) {
  String s = timestamp;
  return s.substring(11, 13).toInt() * 60 + s.substring(14, 16).toInt();
}

// Extends the line through the last two solar readings.
// Returns -1 if it can't tell when targetW will be reached.
float minutesUntil(float targetW) {
  JsonDocument doc;
  if (!fetchSite("calendar_history?kind=power&period=day&time_zone=America%2FChicago", doc))
    return -1;

  JsonArray series = doc["response"]["time_series"];
  int n = series.size();
  if (n < 2) return -1;

  float w1 = series[n - 2]["solar_power"];
  float w2 = series[n - 1]["solar_power"];
  int dt = minuteOfDay(series[n - 1]["timestamp"] | "") -
           minuteOfDay(series[n - 2]["timestamp"] | "");
  if (dt <= 0 || w1 == w2) return -1;

  float minutes = (targetW - w2) / ((w2 - w1) / dt);
  return minutes >= 0 ? minutes : -1;
}

void printRunTime(float minutesFromNow) {
  auto& d = M5Cardputer.Display;
  struct tm t;
  if (!getLocalTime(&t)) {
    d.println("UNABLE TO READ TIME");
    return;
  }

  time_t eta = time(nullptr) + (time_t)(minutesFromNow * 60);
  localtime_r(&eta, &t);
  char buf[12];
  strftime(buf, sizeof(buf), "%I:%M %p", &t);
  d.printf("RUN DRYER AT: %s\n", buf);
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
  float targetW = DRYER_WATTS + loadW;

  if (solarW >= targetW) {
    d.setTextColor(GREEN);
    d.println("RUN DRYER NOW");
    return;
  }

  float minutes = minutesUntil(targetW);
  if (minutes < 0) {
    d.println("WAIT");
  } else {
    printRunTime(minutes);
  }
}
