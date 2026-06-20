# World Map with Real-Time NASA EONET Events

Displays a pixel-art world map on a 320x240 TFT display (CYD / ESP32-2432S028) with real-time volcano and earthquake markers from NASA's EONET (Earth Observation Natural Event Tracking) API.

## Features

- 🗺️ **Pixel-art world map** (80x32 source, scaled to fit 320x240 display)
- 🌋 **Live volcano markers** (orange pixels, display for 24 hours)
- 🟡 **Live earthquake markers** (yellow pixels, real-time updates)
- 🌙 **Day/night slider** at bottom showing current local time
- 📡 **WiFi + API integration** (updates every 5 minutes)
- 🎨 **Color-coded events** with legend

## Hardware Required

- ESP32-2432S028 (CYD) or compatible 320x240 TFT display
- USB power / programming cable
- WiFi network access

## Software Setup

### 1. Install Required Libraries (Arduino IDE)

Go to **Sketch → Include Library → Manage Libraries** and install:

- `TFT_eSPI` by Bodmer (display driver)
- `ArduinoJson` by Benoit Blanchon (JSON parsing)

### 2. Configure TFT_eSPI

**Important**: TFT_eSPI reads pin configuration from its own `User_Setup.h` file, not from this sketch.

If you already have TFT_eSPI working elsewhere, skip this. If not:

1. Locate TFT_eSPI in your Arduino libraries folder
2. Open `User_Setup.h`
3. Uncomment the CYD / ST7789 section:
   ```cpp
   #define ST7789_DRIVER
   #define TFT_WIDTH  320
   #define TFT_HEIGHT 240
   #define SPI_FREQUENCY  40000000  // 40 MHz
   ```
4. Set correct pin assignments for your board

### 3. Get NASA API Key

1. Go to https://api.nasa.gov/
2. Sign up (free) and get your API key
3. Open `eonet_api.h` and replace:
   ```cpp
   #define EONET_API_KEY "YOUR_NASA_API_KEY_HERE"
   ```

### 4. Configure WiFi

Edit `worldmap_test.ino` and set your WiFi credentials:

```cpp
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASSWORD = "YOUR_PASSWORD";
```

### 5. Upload to Board

Select **Board: ESP32 Dev Module** (or your specific CYD variant) and upload.

## How It Works

### Event Detection

- **Every 5 minutes**: Fetches active events from NASA EONET API
- **Volcanoes**: Displayed as **orange pixels** for 24 hours from detection
- **Earthquakes**: Displayed as **yellow pixels** in real-time as long as NASA marks them as "open"

### Display Mapping

The world map uses a 80×32 pixel grid (8 bytes per row):

- **Longitude**: -180° to +180° → X: 0 to 79
- **Latitude**: -90° to +90° → Y: 0 to 31
- Each grid cell is scaled by `MAP_SCALE` (default 4) for display

### Day/Night Slider

The bottom strip shows local time at each longitude:
- 🟡 **Gold**: Daytime
- 🟣 **Purple**: Twilight
- 🔵 **Navy**: Nighttime

## File Structure

```
world-map/
├── worldmap_data.h       # Binary world map data
├── worldmap_draw.h       # World map + day/night rendering
├── eonet_api.h           # API structures & declarations
├── eonet_api.cpp         # NASA API fetching & parsing
├── eonet_draw.h          # Event marker rendering
├── worldmap_test.ino     # Main sketch
└── README.md             # This file
```

## Customization

### Map Position

Adjust `MAP_NUDGE_X` and `MAP_NUDGE_Y` in `worldmap_test.ino` to move the map around.

### Marker Size

Edit the `markerSize` calculation in `eonet_draw.h`:

```cpp
int markerSize = scale > 2 ? 3 : 2;  // pixels
```

### Update Frequency

Change API call rate in `eonet_api.h`:

```cpp
#define API_UPDATE_INTERVAL 300000  // milliseconds (default: 5 min)
```

### Volcano Display Duration

Change how long volcanoes stay visible:

```cpp
#define VOLCANO_DISPLAY_DURATION 86400000  // milliseconds (default: 24 hours)
```

## Troubleshooting

### Display shows nothing

- Check TFT_eSPI is configured correctly (`User_Setup.h`)
- Verify pin assignments for your specific ESP32 variant
- Try the standard TFT_eSPI example to confirm display works

### No events showing

- Check WiFi is connected (status bar should show "WiFi: OK")
- Verify NASA API key is correct in `eonet_api.h`
- Check Serial Monitor for error messages
- Confirm API key has not expired at https://api.nasa.gov/

### WiFi connects but no API data

- Verify you have internet connectivity
- Check firewall isn't blocking HTTPS to `eonet.gsfc.nasa.gov`
- Try with your phone's hotspot to rule out network issues

### Time/timezone incorrect

The day/night slider syncs time via NTP on startup. If time is wrong:

- Check your router's NTP settings
- Try manually setting timezone in `worldmap_test.ino`:
  ```cpp
  configTime(-5 * 3600, 0, "pool.ntp.org");  // EST timezone example
  ```

## API Reference

### NASA EONET

- **Endpoint**: `https://eonet.gsfc.nasa.gov/api/v3/events`
- **Rate limit**: 40 requests/hour per IP (our code does 12/hour = safe)
- **Documentation**: https://eonet.gsfc.nasa.gov/api/v3/docs/

### Event Categories Used

- **ID 1**: Earthquakes
- **ID 6**: Volcanoes

## License

Open source — use and modify freely.

## Credits

- World map data traced from Natural Earth
- TFT_eSPI library by Bodmer
- ArduinoJson library by Benoit Blanchon
- NASA EONET API
