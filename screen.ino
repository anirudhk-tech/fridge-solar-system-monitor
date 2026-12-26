void resetTextStyle() {
  auto& d = M5Cardputer.Display;
  d.setTextDatum(top_left);
  d.setTextSize(2);
  d.setTextColor(GREEN);
}

const int BAR_HEIGHT = 24;

void drawBattery() {
  auto& d = M5Cardputer.Display;
  int level = constrain((int)M5Cardputer.Power.getBatteryLevel(), 0, 100);

  d.fillRect(0, 0, d.width(), BAR_HEIGHT, WHITE);
  d.setTextDatum(middle_right);
  d.setTextSize(2);
  d.setTextColor(BLACK);
  d.drawString(String(level) + "%", d.width() - 4, BAR_HEIGHT / 2);
  d.drawRect(d.width() - 88, 7, 34, 10, BLACK);
  d.fillRect(d.width() - 86, 9, 30 * level / 100, 6, level > 20 ? DARKGREEN : RED);
  resetTextStyle();
}

void drawFree(float freeW) {
  auto& d = M5Cardputer.Display;
  d.setTextDatum(middle_left);
  d.setTextSize(2);
  d.setTextColor(BLACK);
  d.drawString("FREE " + String(max(freeW, 0.0f) / 1000, 1) + " kW", 4, BAR_HEIGHT / 2);
  resetTextStyle();
}

void clearScreen() {
  M5Cardputer.Display.fillScreen(BLACK);
  drawBattery();
  M5Cardputer.Display.setCursor(0, BAR_HEIGHT + 4);
}

void connectWifi() {
  auto& d = M5Cardputer.Display;
  d.setRotation(1);
  clearScreen();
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

void showMessage(const char* line1, const char* line2, int color) {
  auto& d = M5Cardputer.Display;
  int x = d.width() / 2;
  clearScreen();
  d.setTextDatum(middle_center);
  d.setTextSize(2);
  d.setTextColor(color);
  d.drawString(line1, x, 62);
  d.drawString(line2, x, 86);
  resetTextStyle();
}

void showNoSolar() {
  auto& d = M5Cardputer.Display;
  clearScreen();
  d.fillCircle(54, 79, 18, WHITE);
  d.fillCircle(63, 72, 16, BLACK);
  d.setTextDatum(middle_left);
  d.setTextSize(2);
  d.setTextColor(WHITE);
  d.drawString("No solar", 84, 67);
  d.drawString("production", 84, 91);
  resetTextStyle();
}

void showRunNow() {
  auto& d = M5Cardputer.Display;
  int x = d.width() / 2;
  d.fillRect(0, BAR_HEIGHT, d.width(), d.height() - BAR_HEIGHT, GREEN);
  d.setTextDatum(middle_center);
  d.setTextColor(BLACK);
  d.setTextSize(3);
  d.drawString("RUN WASHER", x, 56);
  d.setTextSize(6);
  d.drawString("NOW", x, 101);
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
  d.drawString("RUN WASHER AT:", x, 46);
  d.setTextColor(YELLOW);
  d.setTextSize(5);
  d.drawString(clockText, x, 82);
  d.setTextSize(2);
  d.drawString(amPm, x, 118);
  resetTextStyle();
}
