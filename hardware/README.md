# Hardware Configurations

This document describes supported hardware configurations and provides guidance for adding new boards and sensors.

## Current Configuration

### Primary Setup: QtPy ESP32-S3 Weather Station

**Board**: [Adafruit QtPy ESP32-S3](https://www.adafruit.com/product/5426)
- **MCU**: ESP32-S3 (dual-core 240MHz, WiFi + BLE)
- **Memory**: 8MB Flash, 2MB PSRAM
- **I/O**: STEMMA QT connector for I2C sensors
- **Power**: USB-C, JST battery connector

**Add-ons**:
- **BFF Backpack**: Battery voltage monitoring on A2
- **Battery**: 1000-6000mAh LiPo (JST connector)

**Sensor**: [Adafruit HDC302x](https://www.adafruit.com/product/5636)
- **Type**: Temperature and Humidity
- **Interface**: I2C (STEMMA QT)
- **Address**: 0x44
- **Connection**: Wire1 (STEMMA QT port)

**Power Consumption**:
- Active (WiFi): ~120-160mA
- Active (no WiFi): ~40-80mA
- Deep Sleep: ~10-50µA

**Battery Life** (5-minute intervals):
- 1000mAh: 5-6 days
- 2000mAh: 10-12 days
- 6000mAh: 30-40 days

### Wiring Diagram

```
┌─────────────────────────────────┐
│   Adafruit QtPy ESP32-S3        │
│                                 │
│  [STEMMA QT]──────┐             │
│                   │             │
│  A2 ─────────── Battery         │
│                 Monitor         │
│                 (via BFF)       │
│                                 │
│  USB-C ─────── Power/Programming│
│                                 │
│  JST ───────── LiPo Battery     │
└─────────────────────────────────┘
            │
            │ STEMMA QT Cable
            │
            ↓
    ┌──────────────┐
    │  HDC302x     │
    │  Temp/Humid  │
    │  Sensor      │
    └──────────────┘
```

## Pin Assignments

### QtPy ESP32-S3

| Pin | Function | Usage |
|-----|----------|-------|
| A0 | Analog In | Available |
| A1 | Analog In | Available |
| A2 | Analog In | Battery Voltage (with BFF) |
| A3 | Analog In | Available |
| SCL1 | I2C Clock | STEMMA QT (HDC302x) |
| SDA1 | I2C Data | STEMMA QT (HDC302x) |
| TX | UART | Available |
| RX | UART | Available |
| SCK | SPI | Available |
| MISO | SPI | Available |
| MOSI | SPI | Available |

### I2C Bus Configuration

**Wire1** (STEMMA QT):
- SCL1: GPIO6
- SDA1: GPIO7
- Used for HDC302x sensor

**Wire** (Default):
- SCL: GPIO5
- SDA: GPIO4
- Available for additional sensors

## Supported Boards

### Tested and Working
- ✅ **Adafruit QtPy ESP32-S3** - Primary development board

### Should Work (Untested)
- ⏳ **ESP32-S3 DevKit** - Same chip, different form factor
- ⏳ **ESP32-C3** - Different chip, similar capabilities
- ⏳ **ESP32 WROOM** - Classic ESP32, more power hungry

### Board-Specific Notes

#### QtPy ESP32-S3
- **Pros**: Tiny, STEMMA QT, low power, 2MB PSRAM
- **Cons**: Limited pins
- **I2C**: Use Wire1 for STEMMA QT
- **Battery**: Needs BFF backpack for voltage monitoring

#### ESP32-S3 DevKit
- **Pros**: More pins, breadboard-friendly
- **Cons**: Larger, no STEMMA QT
- **I2C**: Use Wire (default)
- **Battery**: Direct voltage divider to any analog pin

#### ESP32-C3
- **Pros**: Cheaper, RISC-V, low power
- **Cons**: Single core
- **I2C**: Use Wire (default)
- **Battery**: Direct voltage divider

## Supported Sensors

### Temperature & Humidity

#### HDC302x (Current)
- **Interface**: I2C (0x44)
- **Library**: Adafruit_HDC302x
- **Power**: 3.3V, ~0.1mA
- **Range**: -40 to 125°C, 0-100% RH
- **Accuracy**: ±0.2°C, ±2% RH

#### SHT31 (Compatible)
- **Interface**: I2C (0x44 or 0x45)
- **Library**: Adafruit_SHT31
- **Power**: 3.3V, ~0.3mA
- **Range**: -40 to 125°C, 0-100% RH

#### DHT22 (Compatible)
- **Interface**: Digital One-Wire
- **Library**: DHT
- **Power**: 3.3V, ~0.5mA
- **Range**: -40 to 80°C, 0-100% RH
- **Note**: Slower, less accurate

### Air Quality

#### BME680 (Planned)
- **Interface**: I2C (0x76 or 0x77)
- **Library**: Adafruit_BME680
- **Sensors**: Temp, Humidity, Pressure, Gas
- **Power**: 3.3V, ~12mA active

#### SGP30 (Planned)
- **Interface**: I2C (0x58)
- **Library**: Adafruit_SGP30
- **Sensors**: eCO2, TVOC
- **Power**: 3.3V, ~48mA

### Light

#### TSL2591 (Planned)
- **Interface**: I2C (0x29)
- **Library**: Adafruit_TSL2591
- **Sensors**: Lux (light intensity)
- **Power**: 3.3V, ~0.3mA

#### VEML7700 (Planned)
- **Interface**: I2C (0x10)
- **Library**: Adafruit_VEML7700
- **Sensors**: Lux (light intensity)
- **Power**: 3.3V, ~0.2mA

### Soil Moisture

#### Capacitive Sensor (Planned)
- **Interface**: Analog
- **Power**: 3.3V, ~5mA
- **Range**: 0-100% (calibration required)

### Motion

#### PIR (Planned)
- **Interface**: Digital GPIO
- **Power**: 3.3V, ~0.1mA
- **Range**: ~5-7 meters

## Adding New Hardware

### Adding a New Board

1. **Create board-specific configuration**:
   ```cpp
   // In your sketch
   #if defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3)
     #define BOARD_NAME "QtPy-ESP32-S3"
     #define I2C_BUS Wire1
     #define BATTERY_PIN A2
   #elif defined(ARDUINO_ESP32S3_DEV)
     #define BOARD_NAME "ESP32-S3-DevKit"
     #define I2C_BUS Wire
     #define BATTERY_PIN A0
   #endif
   ```

2. **Test basic functionality**:
   - Serial communication
   - WiFi connection
   - I2C bus
   - Battery monitoring
   - Deep sleep wake-up

3. **Measure power consumption**:
   - Active mode (WiFi on)
   - Active mode (WiFi off)
   - Deep sleep mode

4. **Update this document** with your findings!

### Adding a New Sensor

1. **Determine sensor interface**:
   - I2C: Easiest, just connect to STEMMA QT or I2C pins
   - SPI: More complex, requires multiple pins
   - Analog: Simple, just read voltage
   - Digital: GPIO, library-dependent

2. **Install sensor library**:
   ```cpp
   #include <Adafruit_YourSensor.h>
   ```

3. **Create sensor initialization function**:
   ```cpp
   bool initializeSensor() {
     DEBUG_PRINTLN("Initializing YourSensor...");
     
     if (!sensor.begin(I2C_ADDRESS, &I2C_BUS)) {
       DEBUG_PRINTLN("Sensor not found!");
       return false;
     }
     
     DEBUG_PRINTLN("Sensor initialized!");
     return true;
   }
   ```

4. **Create sensor reading function**:
   ```cpp
   bool readSensor(float &value1, float &value2) {
     DEBUG_PRINTLN("Reading sensor...");
     
     if (!sensor.read()) {
       DEBUG_PRINTLN("Read failed!");
       return false;
     }
     
     value1 = sensor.getValue1();
     value2 = sensor.getValue2();
     
     DEBUG_PRINT("Value1: ");
     DEBUG_PRINTLN(value1);
     DEBUG_PRINT("Value2: ");
     DEBUG_PRINTLN(value2);
     
     return true;
   }
   ```

5. **Create Adafruit IO feeds**:
   ```cpp
   AdafruitIO_Feed *value1Feed = io.feed("yourgroup.value1");
   AdafruitIO_Feed *value2Feed = io.feed("yourgroup.value2");
   ```

6. **Update main loop** to read and publish sensor data

7. **Document your sensor** in this file!

## Multi-Sensor Configuration Strategy

### Option 1: CPU ID-Based Configuration

Use the ESP32's unique chip ID to determine configuration:

```cpp
#include <esp_system.h>

uint64_t getChipID() {
  uint64_t chipid;
  esp_efuse_mac_get_default((uint8_t*)(&chipid));
  return chipid;
}

void configureDevice() {
  uint64_t chipID = getChipID();
  
  switch (chipID) {
    case 0x123456789ABC:  // Kitchen sensor
      deviceName = "kitchen";
      sensorType = HDC302X;
      sleepDuration = 300;
      break;
      
    case 0x987654321DEF:  // Garden sensor
      deviceName = "garden";
      sensorType = SOIL_MOISTURE;
      sleepDuration = 600;
      break;
      
    default:
      deviceName = "unknown";
      sensorType = GENERIC;
      sleepDuration = 300;
  }
  
  DEBUG_PRINT("Device: ");
  DEBUG_PRINTLN(deviceName);
}
```

**Pros**:
- Single codebase for all devices
- No configuration files needed
- Automatic device identification

**Cons**:
- Need to record chip IDs
- Code changes required to add new devices
- Switch statement gets large

### Option 2: Configuration File

Create a `config.h` file for each device:

```cpp
// config.h (per device)
#define DEVICE_NAME "kitchen-sensor"
#define DEVICE_LOCATION "kitchen"
#define SENSOR_TYPE HDC302X
#define HAS_BATTERY true
#define SLEEP_DURATION 300
#define AIO_GROUP "kitchen"
```

**Pros**:
- Clear configuration
- Easy to modify
- Can include comments

**Cons**:
- Must swap file for each device
- Easy to upload wrong config

### Option 3: Runtime Configuration (Advanced)

Store configuration in EEPROM or SPIFFS:

```cpp
#include <Preferences.h>

Preferences prefs;

void loadConfig() {
  prefs.begin("sensor-config", false);
  
  String deviceName = prefs.getString("name", "unknown");
  int sensorType = prefs.getInt("sensor", 0);
  int sleepDur = prefs.getInt("sleep", 300);
  
  prefs.end();
}
```

**Pros**:
- Configuration persists across uploads
- Can update via web interface or serial
- No code changes needed

**Cons**:
- More complex implementation
- Requires initial configuration step
- Debug harder if config corrupted

### Recommended Approach

For **initial development**: Use Option 2 (config.h) - simple and clear

For **production deployment**: Use Option 1 (CPU ID) - automatic and reliable

For **advanced users**: Use Option 3 (Runtime) - most flexible

## Power Budget Examples

### Kitchen Sensor (5-min intervals)
- Board: QtPy ESP32-S3
- Sensor: HDC302x (low power)
- Battery: 2000mAh
- Expected Life: ~12 days
- Debug: Serial only (USB during testing)

### Garden Sensor (15-min intervals)
- Board: ESP32-C3
- Sensor: Soil Moisture
- Battery: 6000mAh (4×AA)
- Expected Life: ~60 days
- Debug: None (deployed)

### Weather Station (10-min intervals)
- Board: QtPy ESP32-S3
- Sensors: HDC302x + TSL2591
- Battery: 2000mAh
- Expected Life: ~8 days (dual sensors)
- Debug: Remote only (monitoring)

## Shopping List

### Basic Kit (Current Setup)
- Adafruit QtPy ESP32-S3: $13
- HDC302x Sensor: $12
- STEMMA QT Cable: $1
- BFF Backpack: $7
- LiPo Battery (2000mAh): $13
- **Total**: ~$46

### Expansion Options
- Additional sensors: $10-30 each
- Larger battery: $15-25
- Weatherproof enclosure: $10-20
- Solar panel: $20-30

## Troubleshooting

### Sensor Not Detected
1. Check I2C address with scanner
2. Verify connections (especially GND)
3. Try different I2C bus (Wire vs Wire1)
4. Check sensor power requirements

### High Power Consumption
1. Verify deep sleep is working
2. Check I2C power-down is called
3. Disable pull-up resistors if possible
4. Measure current in sleep mode

### Inconsistent Readings
1. Add sensor warm-up delay
2. Check for interference
3. Verify voltage stability
4. Read multiple times and average

### Battery Drains Quickly
1. Increase sleep duration
2. Disable debug logging
3. Check for sensor issues
4. Measure actual current draw

## Future Hardware Plans

### Planned Additions
- [ ] ESP32-C3 configuration
- [ ] BME680 air quality sensor
- [ ] Solar panel integration
- [ ] E-ink display option
- [ ] LoRa wireless option
- [ ] Waterproof enclosure designs

### Requested Features
- [ ] OTA updates
- [ ] SD card logging
- [ ] LCD display
- [ ] RGB status LED
- [ ] Buzzer for alerts

## Contributing

Found a configuration that works? Add it to this document!

Format:
1. Board name and link
2. Sensor(s) used
3. Pin assignments
4. Power consumption
5. Any special notes or gotchas

Your contributions help the community! 🙏
