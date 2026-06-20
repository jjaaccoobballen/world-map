// World Map + NASA EONET Events Display
// Shows real-time volcanoes and earthquakes on a world map
// - Orange pixels: Active volcanoes (display for 24 hours)
// - Yellow pixels: Earthquakes (real-time from NASA EONET API)
// 
// Requirements:
// 1. Install TFT_eSPI library (for display)
// 2. Install ArduinoJson library (for API parsing)
// 3. Get free NASA API key from https://api.nasa.gov/
// 4. Set WiFi credentials below
// 5. Update EONET_API_KEY in eonet_api.h

#include <TFT_eSPI.h>
#include <WiFi.h>
#include <time.h>
#include "worldmap_draw.h"
#include "eonet_draw.h"
#include "eonet_api.h"

TFT_eSPI tft = TFT_eSPI();

// ============ WiFi Configuration ============
const char* WIFI_SSID = "YOUR_SSID";        // Change to your WiFi network
const char* WIFI_PASSWORD = "YOUR_PASSWORD"; // Change to your WiFi password

// ============ Map Position ============
const int MAP_NUDGE_X = -2;   // shift left by 2px
const int MAP_NUDGE_Y = 3;    // shift down by 3px
const int MAP_SCALE = 4;      // Pixel scale factor

// ============ Timing ============
uint32_t lastScreenUpdate = 0;
#define SCREEN_UPDATE_INTERVAL 5000  // Redraw every 5 seconds

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n[SETUP] Starting World Map + EONET Events Display");

  // Initialize display
  tft.init();
  tft.setRotation(1);   // landscape, 320x240
  tft.fillScreen(TFT_BLACK);
  
  Serial.println("[SETUP] Display initialized");

  // Connect to WiFi
  connectToWiFi();

  // Initial draw
  redrawScreen();
}

void loop() {
  uint32_t now = millis();

  // Clear expired events (volcanoes older than 24h)
  clearExpiredEvents();

  // Fetch new events from NASA API (rate limited to every 5 minutes)
  if (now - lastAPICall > API_UPDATE_INTERVAL) {
    fetchEONETEvents();
  }

  // Redraw screen periodically
  if (now - lastScreenUpdate > SCREEN_UPDATE_INTERVAL) {
    redrawScreen();
    lastScreenUpdate = now;
  }

  delay(100);
}

void connectToWiFi() {
  Serial.printf("[WiFi] Connecting to '%s'...\n", WIFI_SSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WiFi] Connected!");
    Serial.printf("[WiFi] IP Address: %s\n", WiFi.localIP().toString().c_str());
    
    // Sync time from NTP
    Serial.println("[WiFi] Syncing time with NTP...");
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    delay(2000);
  } else {
    Serial.println("[WiFi] Failed to connect. Retrying in loop...");
  }
}

void redrawScreen() {
  // Draw world map
  drawWorldMap(tft, MAP_SCALE, MAP_NUDGE_X, MAP_NUDGE_Y);

  // Draw day/night slider (if UTC time is available)
  float utcHour = 12.0f;  // Default to noon
  time_t now = time(nullptr);
  if (now > 24 * 3600) {  // If time synced (after Jan 1, 1970)
    struct tm* timeinfo = gmtime(&now);
    utcHour = timeinfo->tm_hour + (timeinfo->tm_min / 60.0f);
  }
  drawDayNightSlider(tft, utcHour, MAP_SCALE);

  // Draw event markers (volcanoes & earthquakes)
  drawEventMarkers(tft, MAP_SCALE, MAP_NUDGE_X, MAP_NUDGE_Y);

  // Draw legend
  drawEventLegend(tft, 10, 10);

  // Draw status info
  drawStatusBar();
}

void drawStatusBar() {
  // Draw event count and WiFi status at bottom
  String statusText = "Events: ";
  statusText += eventCount;
  statusText += " | WiFi: ";
  statusText += (WiFi.isConnected() ? "OK" : "OFF");

  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(220, 225);
  tft.print(statusText);
}
