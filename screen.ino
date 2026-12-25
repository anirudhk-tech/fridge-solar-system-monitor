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

void showRunNow() {
  auto& d = M5Cardputer.Display;
  int x = d.width() / 2;
  d.fillScreen(GREEN);
  d.setTextColor(BLACK);
  d.setTextDatum(middle_center);
  d.setTextSize(4);
  d.drawString("RUN DRYER", x, 40);
  d.setTextSize(7);
  d.drawString("NOW", x, 95);
  resetTextStyle();
}

void showRunAt(const struct tm& t) {
  char clockText[6];
  char amPm[3];
  strftime(clockText, sizeof(clockText), "%I:%M", &t);
  strftime(amPm, sizeof(amPm), "%p", &t);

  auto& d = M5Cardputer.Display;
  int x = d.width() / 2;
  clearScreen();
  d.setTextDatum(middle_center);
  d.setTextColor(WHITE);
  d.setTextSize(2);
  d.drawString("RUN DRYER AT:", x, 18);
  d.setTextColor(YELLOW);
  d.setTextSize(7);
  d.drawString(clockText, x, 66);
  d.setTextSize(3);
  d.drawString(amPm, x, 115);
  resetTextStyle();
}
