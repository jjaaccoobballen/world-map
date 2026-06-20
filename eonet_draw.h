#pragma once
#include "eonet_api.h"
#include "worldmap_data.h"

// Draw event indicators on top of the map
template <typename T>
void drawEventMarkers(T &lcd, int scale = 4, int nudgeX = 0, int nudgeY = 0) {
  const int drawW = WORLDMAP_W * scale;
  const int drawH = WORLDMAP_H * scale;
  const int offsetX = (lcd.width() - drawW) / 2 + nudgeX;
  const int offsetY = (lcd.height() - drawH) / 2 + nudgeY;

  for (int i = 0; i < eventCount; i++) {
    if (!activeEvents[i].isActive) continue;

    int gx = mapLonToGridX(activeEvents[i].longitude);
    int gy = mapLatToGridY(activeEvents[i].latitude);

    // Calculate pixel position on screen
    int pixelX = offsetX + gx * scale;
    int pixelY = offsetY + gy * scale;

    // Choose color based on event type
    uint16_t color;
    if (activeEvents[i].eventType == EVENT_VOLCANO) {
      // Orange for volcanoes
      color = lcd.color565(255, 140, 0);  // RGB(255, 140, 0)
    } else {
      // Yellow for earthquakes
      color = lcd.color565(255, 255, 0);  // RGB(255, 255, 0)
    }

    // Draw a filled circle (or square if circle not available)
    // Using filled rectangle as a circle placeholder
    // For better circles, you could use lcd.drawCircle + fillCircle if your library supports it
    
    int markerSize = scale > 2 ? 3 : 2;  // Slightly larger marker at larger scales
    
    // Draw a small cross/plus as marker
    lcd.fillRect(pixelX + scale/2 - markerSize/2, pixelY, markerSize, markerSize, color);
    lcd.fillRect(pixelX, pixelY + scale/2 - markerSize/2, markerSize, markerSize, color);
    
    // Draw a small border to make it more visible
    lcd.drawRect(pixelX + scale/2 - markerSize/2 - 1, pixelY - 1, markerSize + 2, markerSize + 2, TFT_WHITE);
  }
}

// Draw a legend at the top or bottom of screen
template <typename T>
void drawEventLegend(T &lcd, int xPos = 10, int yPos = 10, int scale = 4) {
  uint16_t volcanoColor = lcd.color565(255, 140, 0);   // Orange
  uint16_t earthquakeColor = lcd.color565(255, 255, 0); // Yellow

  // Volcano legend
  lcd.fillRect(xPos, yPos, 8, 8, volcanoColor);
  lcd.drawRect(xPos - 1, yPos - 1, 10, 10, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE);
  lcd.setCursor(xPos + 12, yPos);
  lcd.setTextSize(1);
  lcd.print("Volcano");

  // Earthquake legend
  int yPos2 = yPos + 12;
  lcd.fillRect(xPos, yPos2, 8, 8, earthquakeColor);
  lcd.drawRect(xPos - 1, yPos2 - 1, 10, 10, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE);
  lcd.setCursor(xPos + 12, yPos2);
  lcd.setTextSize(1);
  lcd.print("Earthquake");
}
