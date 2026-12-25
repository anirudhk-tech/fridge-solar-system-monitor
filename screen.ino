void clearScreen() {
  M5Cardputer.Display.fillScreen(BLACK);
  M5Cardputer.Display.setCursor(0, 0);
}

// Blocks until connected.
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
