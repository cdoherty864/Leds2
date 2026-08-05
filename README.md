# Leds2

ESP32-based WiFi-controlled LED strip controller with a modern web interface. Control addressable WS2812B LED strips remotely through your browser with 8 different animation effects, color presets, and brightness control.

## Features

- **8 Built-in Effects**
  - Solid - Single color display
  - Rainbow - Cycling rainbow animation
  - Glitter - Rainbow with sparkling white pixels
  - Confetti - Random colored pixels
  - Sinelon - Single moving dot with fade trail
  - Fire - Realistic fire simulation
  - Theater Chase - Animated theater marquee
  - Twinkle - Twinkling star effect

- **Web Interface**
  - Responsive dark-themed HTML5 UI
  - Real-time status updates
  - Brightness slider (0-255)
  - 7 color presets (red, green, blue, white, purple, orange, yellow)
  - Auto-cycle mode (switches effects every 10 seconds)

- **WiFi Connectivity**
  - Automatic connection with retry logic
  - mDNS support for easy local network access
  - Automatic reconnection on connection loss
  - Connection status monitoring

- **REST API**
  - Full HTTP API for programmatic control
  - JSON status endpoint
  - Easy integration with home automation systems

## Hardware Requirements

- **ESP32 Development Board** (ESP32 Dev Board or compatible)
- **WS2812B LED Strip** (addressable RGB LEDs, GRB color order)
  - Default configuration: 300 LEDs
  - Data pin: GPIO 2
- **Power Supply**: 5V DC, at least 2A (depends on LED count)
- **Connections**:
  - LED strip data line to GPIO 2
  - LED strip ground to ESP32 ground
  - LED strip power to external 5V power supply

## Software Dependencies

- [PlatformIO](https://platformio.org/) - Build system and development platform
- [Arduino Framework](https://www.arduino.cc/) - ESP32 Arduino core
- [FastLED Library](https://github.com/FastLED/FastLED) (v3.7.0+) - LED control and animation

## Installation

### 1. Clone the Repository

```bash
git clone <your-repo-url>
cd Leds2
```

### 2. Configure WiFi Credentials

Edit `platformio.ini` and update the WiFi settings:

```ini
build_flags =
    ; ... other flags ...
    -DWIFI_SSID=\"YourNetworkName\"
    -DWIFI_PASSWORD=\"YourPassword\"
    -DMDNS_HOSTNAME=\"leds\"
```

### 3. (Optional) Adjust Hardware Configuration

If your setup differs from the defaults, modify `platformio.ini`:

```ini
build_flags =
    -DCOLOR_ORDER=GRB      ; LED color order (GRB, RGB, etc.)
    -DLED_TYPE=WS2812B     ; LED type
    -DNUM_LEDS=300         ; Number of LEDs in your strip
```

### 4. Build and Upload

Using PlatformIO CLI:

```bash
pio run --target upload
```

Or using PlatformIO IDE: Click the "Upload" button in the PlatformIO toolbar.

### 5. Monitor Serial Output

```bash
pio device monitor
```

You should see connection status messages at 115200 baud.

## Usage

### Accessing the Web Interface

After the ESP32 connects to WiFi, access the web interface using one of these methods:

1. **mDNS** (easiest): `http://leds.local/` (works on most devices)
2. **IP Address**: Check serial monitor for the assigned IP, then visit `http://<ip-address>/`

### Web Interface Controls

- **Effect Buttons**: Click any of the 8 effect buttons to change the animation
- **Brightness Slider**: Drag to adjust brightness (0-255)
- **Color Swatches**: Click a color to set solid color mode
- **Auto-Cycle Toggle**: Enable to automatically switch effects every 10 seconds
- **Status Line**: Shows current effect, brightness, and cycle mode

## REST API Reference

The controller exposes the following HTTP endpoints:

### Get Status

```http
GET /status
```

Returns JSON with current state:

```json
{
  "effect": 2,
  "brightness": 128,
  "cycle": false
}
```

### Set Effect

```http
GET /effect?value=<0-7>
```

Effects: 0=Solid, 1=Rainbow, 2=Glitter, 3=Confetti, 4=Sinelon, 5=Fire, 6=TheaterChase, 7=Twinkle

### Set Brightness

```http
GET /brightness?value=<0-255>
```

### Set Color

```http
GET /color?value=<color>
```

Colors: `red`, `green`, `blue`, `white`, `purple`, `orange`, `yellow`

### Toggle Auto-Cycle

```http
GET /cycle?value=<0|1>
```

0 = off, 1 = on

### Examples

```bash
# Set to rainbow effect
curl http://leds.local/effect?value=1

# Set brightness to 50%
curl http://leds.local/brightness?value=128

# Set solid red
curl http://leds.local/color?value=red

# Enable auto-cycle
curl http://leds.local/cycle?value=1

# Get current status
curl http://leds.local/status
```

## Project Structure

```
Leds2/
├── src/
│   ├── main.cpp              # Application entry point
│   ├── LedController.h       # LED controller class header
│   ├── LedController.cpp     # LED controller implementation & web UI
│   ├── WifiManager.h         # WiFi manager class header
│   └── WifiManager.cpp       # WiFi connection management
├── include/                  # Additional headers (if needed)
├── lib/                      # Custom libraries (if needed)
├── test/                     # Unit tests (if needed)
├── platformio.ini            # PlatformIO configuration
└── README.md                 # This file
```

## Configuration

### LED Strip Settings

Modify in `platformio.ini`:

- `NUM_LEDS`: Number of LEDs in your strip (default: 300)
- `LED_TYPE`: Type of LED strip (default: WS2812B)
- `COLOR_ORDER`: Color byte order (default: GRB)
- Data pin is set to GPIO 2 in code

### WiFi Settings

Modify in `platformio.ini`:

- `WIFI_SSID`: Your WiFi network name
- `WIFI_PASSWORD`: Your WiFi password
- `MDNS_HOSTNAME`: mDNS hostname (default: "leds" → `leds.local`)

### Animation Settings

Edit in source code:

- **Animation FPS**: 120 (in `LedController.cpp`)
- **Auto-cycle interval**: 10000ms (in `LedController.cpp`)
- **Max power**: 5V, 2000mA (in `LedController.cpp`)

## Technical Details

- **Controller**: ESP32 (Espressif32 platform)
- **Language**: C++17
- **Build System**: PlatformIO
- **Web Server**: ESP32 native WebServer on port 80
- **Animation Library**: FastLED 3.7.0
- **Refresh Rate**: 120 FPS
- **Serial Baud**: 115200

## Troubleshooting

### Cannot Connect to WiFi

1. Verify SSID and password in `platformio.ini`
2. Check serial monitor for connection messages
3. Ensure 2.4GHz WiFi is available (ESP32 doesn't support 5GHz)

### Cannot Access Web Interface

1. Check serial monitor for IP address
2. Try IP address directly if mDNS doesn't work
3. Ensure device is on same network as ESP32
4. Some networks block mDNS - use IP address instead

### LEDs Not Working

1. Verify GPIO 2 connection to LED data pin
2. Check power supply is adequate (WS2812B: ~60mA per LED at full white)
3. Verify `COLOR_ORDER` setting matches your LED strip
4. Check `NUM_LEDS` matches your strip length

### Effects Look Wrong

1. Adjust `COLOR_ORDER` in `platformio.ini` (try RGB if GRB doesn't work)
2. Ensure common ground between ESP32 and LED strip
3. Check data line quality - keep short (<6 feet) or use level shifter

## Contributing

Feel free to submit issues and enhancement requests.

## License

See project license file or contact repository owner.

## Acknowledgments

- Fire effect algorithm by Mark Kriegsman
- Built with [FastLED](https://github.com/FastLED/FastLED) library
- Powered by [PlatformIO](https://platformio.org/)
