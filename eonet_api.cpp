#include "eonet_api.h"

// Global event storage
EventData activeEvents[MAX_EVENTS];
int eventCount = 0;
uint32_t lastAPICall = 0;

bool fetchEONETEvents() {
  uint32_t now = millis();
  
  // Rate limit API calls to every 5 minutes
  if (now - lastAPICall < API_UPDATE_INTERVAL) {
    return true;  // Still valid data
  }

  if (!WiFi.isConnected()) {
    Serial.println("[EONET] WiFi not connected, skipping API call");
    return false;
  }

  HTTPClient http;
  String url = String(EONET_API_URL) + "?api_key=" + EONET_API_KEY + "&status=open";
  
  Serial.println("[EONET] Fetching events from NASA...");
  http.begin(url);
  http.setTimeout(EONET_TIMEOUT);
  
  int httpCode = http.GET();
  
  if (httpCode != 200) {
    Serial.printf("[EONET] HTTP Error: %d\n", httpCode);
    http.end();
    return false;
  }

  String response = http.getString();
  http.end();
  
  lastAPICall = now;
  return parseEONETResponse(response);
}

bool parseEONETResponse(const String &response) {
  StaticJsonDocument<16384> doc;  // Large buffer for API response
  DeserializationError error = deserializeJson(doc, response);

  if (error) {
    Serial.printf("[EONET] JSON parse failed: %s\n", error.c_str());
    return false;
  }

  // Clear old events first
  eventCount = 0;
  uint32_t now = millis();

  JsonArray events = doc["events"].as<JsonArray>();
  
  for (JsonObject event : events) {
    if (eventCount >= MAX_EVENTS) break;  // Prevent overflow

    const char* title = event["title"] | "Unknown Event";
    JsonArray categories = event["categories"];
    
    uint8_t eventType = 255;  // Invalid
    
    // Check event category
    for (JsonObject cat : categories) {
      int catId = cat["id"];
      
      // Volcano = ID 6, Earthquake = ID 1
      if (catId == 6) {
        eventType = EVENT_VOLCANO;
        break;
      } else if (catId == 1) {
        eventType = EVENT_EARTHQUAKE;
        break;
      }
    }

    // Skip if not volcano or earthquake
    if (eventType == 255) continue;

    // Get geometry (location)
    JsonArray geometries = event["geometry"];
    if (geometries.size() == 0) continue;

    JsonObject geo = geometries[0];
    JsonArray coords = geo["coordinates"];
    
    if (coords.size() < 2) continue;

    float longitude = coords[0];
    float latitude = coords[1];
    
    // Validate coordinates
    if (latitude < -90 || latitude > 90 || longitude < -180 || longitude > 180) {
      continue;
    }

    // Get event timestamp
    const char* dateStr = event["date"] | "";
    uint32_t timestamp = now;  // Default to now if can't parse

    // Store event
    activeEvents[eventCount].latitude = latitude;
    activeEvents[eventCount].longitude = longitude;
    activeEvents[eventCount].eventType = eventType;
    activeEvents[eventCount].timestamp = timestamp;
    activeEvents[eventCount].createdAt = now;
    activeEvents[eventCount].isActive = true;
    strncpy(activeEvents[eventCount].title, title, sizeof(activeEvents[eventCount].title) - 1);
    activeEvents[eventCount].title[sizeof(activeEvents[eventCount].title) - 1] = '\0';

    Serial.printf("[EONET] Added %s at (%.2f, %.2f): %s\n",
                  eventType == EVENT_VOLCANO ? "VOLCANO" : "EARTHQUAKE",
                  latitude, longitude, title);

    eventCount++;
  }

  Serial.printf("[EONET] Total active events: %d\n", eventCount);
  return true;
}

void clearExpiredEvents() {
  uint32_t now = millis();
  int newCount = 0;

  for (int i = 0; i < eventCount; i++) {
    uint32_t age = now - activeEvents[i].createdAt;
    
    bool shouldKeep = true;

    // Volcanoes display for 24 hours
    if (activeEvents[i].eventType == EVENT_VOLCANO) {
      if (age > VOLCANO_DISPLAY_DURATION) {
        shouldKeep = false;
        Serial.printf("[EONET] Expired volcano: %s\n", activeEvents[i].title);
      }
    }
    // Earthquakes stay as long as NASA marks them as "open"
    // (They get removed on next API call if NASA closes them)

    if (shouldKeep) {
      if (newCount != i) {
        activeEvents[newCount] = activeEvents[i];
      }
      newCount++;
    }
  }

  eventCount = newCount;
}

// Convert world map longitude (-180 to 180) to grid X (0 to 79)
int mapLonToGridX(float lon) {
  // Normalize to 0-360
  float normalizedLon = lon + 180.0f;
  
  // Map to grid (0-79, since WORLDMAP_W = 80)
  int gx = (int)((normalizedLon / 360.0f) * 80);
  
  // Clamp to valid range
  if (gx < 0) gx = 0;
  if (gx > 79) gx = 79;
  
  return gx;
}

// Convert world map latitude (-90 to 90) to grid Y (0 to 31)
int mapLatToGridY(float lat) {
  // Normalize to 0-180
  float normalizedLat = 90.0f - lat;  // Flip because Y increases downward
  
  // Map to grid (0-31, since WORLDMAP_H = 32)
  int gy = (int)((normalizedLat / 180.0f) * 32);
  
  // Clamp to valid range
  if (gy < 0) gy = 0;
  if (gy > 31) gy = 31;
  
  return gy;
}
