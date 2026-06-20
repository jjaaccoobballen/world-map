#pragma once
#include "worldmap_data.h"
#include <math.h>

// World map rendering with day/night slider
// nudgeX / nudgeY: small cosmetic offset so the silhouette sits exactly
// where it looks best on the panel (negative X = left, positive Y = down).

template <typename T>
void drawWorldMap(T &lcd, int scale = 4, int nudgeX = 0, int nudgeY = 0, uint16_t landColor = TFT_WHITE, uint16_t bgColor = TFT_BLACK) {
  const int drawW = WORLDMAP_W * scale;
  const int drawH = WORLDMAP_H * scale;
  const int offsetX = (lcd.width()  - drawW) / 2 + nudgeX;
  const int offsetY = (lcd.height() - drawH) / 2 + nudgeY;

  lcd.fillScreen(bgColor);

  for (int y = 0; y < WORLDMAP_H; y++) {
    int x = 0;
    while (x < WORLDMAP_W) {
      uint8_t byte = pgm_read_byte(&worldmap_bits[y][x / 8]);
      bool land = (byte >> (7 - (x % 8))) & 0x01;

      if (!land) { x++; continue; }

      int runStart = x;
      while (x < WORLDMAP_W) {
        uint8_t b = pgm_read_byte(&worldmap_bits[y][x / 8]);
        bool l = (b >> (7 - (x % 8))) & 0x01;
        if (!l) break;
        x++;
      }
      int runLen = x - runStart;

      lcd.fillRect(offsetX + runStart * scale, offsetY + y * scale, runLen * scale, scale, landColor);
    }
  }
}

// Day/night slider at bottom of screen
#define SLIDER_COLS    WORLDMAP_W   // 80 -- matches the map's column count
#define SLIDER_H       12
#define TWILIGHT_DEG   8.0f         // half-width of the dawn/dusk band, in degrees

template <typename T>
void drawDayNightSlider(T &lcd, float utcHour, int scale = 4, bool showHomeMarker = true, float homeLon = -5.1f) {
  const int sliderY  = lcd.height() - SLIDER_H;
  const int sliderW  = SLIDER_COLS * scale;
  const int offsetX  = (lcd.width() - sliderW) / 2;

  uint16_t dayColor      = lcd.color565(255, 196, 64);  // warm gold
  uint16_t twilightColor = lcd.color565(90, 64, 120);   // dusky purple
  uint16_t nightColor    = lcd.color565(12, 12, 34);    // near-black navy
  uint16_t markerColor   = TFT_WHITE;

  for (int gx = 0; gx < SLIDER_COLS; gx++) {
    float lon = -180.0f + (gx + 0.5f) * (360.0f / SLIDER_COLS);

    // hour angle: 0 = solar noon at this longitude, ±90 = sunrise/sunset
    float H = (utcHour - 12.0f) * 15.0f + lon;
    while (H > 180.0f)  H -= 360.0f;
    while (H < -180.0f) H += 360.0f;
    float absH = fabsf(H);

    uint16_t col;
    if (absH < 90.0f - TWILIGHT_DEG)       col = dayColor;
    else if (absH < 90.0f + TWILIGHT_DEG)  col = twilightColor;
    else                                   col = nightColor;

    lcd.fillRect(offsetX + gx * scale, sliderY, scale, SLIDER_H, col);
  }

  if (showHomeMarker) {
    int gx = (int)((homeLon + 180.0f) / (360.0f / SLIDER_COLS));
    gx = constrain(gx, 0, SLIDER_COLS - 1);
    lcd.fillRect(offsetX + gx * scale, sliderY, scale, 2, markerColor);
  }
}
