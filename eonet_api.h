#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <HTTPClient.h>

// NASA EONET API configuration
#define EONET_API_KEY "YOUR_NASA_API_KEY_HERE"  // Replace with your key from https://api.nasa.gov/
#define EONET_API_URL "https://eonet.gsfc.nasa.gov/api/v3/events"
#define EONET_TIMEOUT 10000  // 10 seconds

// Event types
#define EVENT_VOLCANO 0
#define EVENT_EARTHQUAKE 1

struct EventData {
  float latitude;
  float longitude;
  uint8_t eventType;     // 0 = volcano, 1 = earthquake
  uint32_t timestamp;    // Unix timestamp of event start
  uint32_t createdAt;    // When we added it (for 24hr expiration)
  char title[96];
  bool isActive;
};

// Store up to 50 active events
#define MAX_EVENTS 50
extern EventData activeEvents[MAX_EVENTS];
extern int eventCount;
extern uint32_t lastAPICall;
#define API_UPDATE_INTERVAL 300000  // Update every 5 minutes (300000ms)
#define VOLCANO_DISPLAY_DURATION 86400000  // 24 hours in milliseconds

// Function declarations
bool fetchEONETEvents();
bool parseEONETResponse(const String &response);
void updateEventTimestamps();
void clearExpiredEvents();
int mapLonToGridX(float lon);
int mapLatToGridY(float lat);
