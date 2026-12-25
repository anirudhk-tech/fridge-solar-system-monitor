void clearScreen() {
  M5Cardputer.Display.fillScreen(BLACK);
  M5Cardputer.Display.setCursor(0, 0);
}

void connectWifi() {
  auto& d = M5Cardputer.Display;
  clearScreen();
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

  d.setTextColor(GREEN);
  d.println("\n\nConnected!\n");
  d.println(WiFi.localIP());
}

void showTokenStatus() {
  auto& d = M5Cardputer.Display;
  clearScreen();
  if (setupTokens()) {
    d.setTextColor(GREEN);
    d.println("Tokens OK.");
  } else {
    d.setTextColor(RED);
    d.println("Missing tokens.");
  }
}

void resetTextStyle() {
  auto& d = M5Cardputer.Display;
  d.setTextDatum(top_left);
  d.setTextSize(2);
  d.setTextColor(GREEN);
}

void showRow(int top, const String& name, float minutes) {
  auto& d = M5Cardputer.Display;
  int x = d.width() / 2;
  int labelY = top + 12;
  int valueY = top + 45;
  d.setTextDatum(middle_center);
  d.setTextSize(2);

  if (minutes == RUN_NOW) {
    d.fillRect(0, top, d.width(), 67, GREEN);
    d.setTextColor(BLACK);
    d.drawString(name, x, labelY);
    d.setTextSize(5);
    d.drawString("NOW", x, valueY);
    return;
  }

  d.setTextColor(WHITE);
  if (minutes < 0) {
    d.drawString(name, x, labelY);
    d.setTextSize(5);
    d.drawString("WAIT", x, valueY);
    return;
  }

  d.drawString(name + " AT:", x, labelY);
  d.setTextColor(YELLOW);

  struct tm t;
  if (!getLocalTime(&t)) {
    d.drawString("UNABLE TO READ TIME", x, valueY);
    return;
  }

  time_t eta = time(nullptr) + (time_t)(minutes * 60);
  localtime_r(&eta, &t);
  char clockText[6];
  char amPm[3];
  strftime(clockText, sizeof(clockText), "%I:%M", &t);
  strftime(amPm, sizeof(amPm), "%p", &t);

  d.setTextSize(5);
  d.drawString(clockText, x - 16, valueY);
  d.setTextSize(2);
  d.drawString(amPm, x + 79, valueY);
}
