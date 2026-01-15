# Power Saving & Remote Logging Guide

## Power Saving Features

### I2C Bus Power Down

The library now includes `powerDownI2C()` to reduce power consumption during deep sleep by:
1. Deinitializing the I2C bus (`Wire.end()`)
2. Setting I2C pins to INPUT mode (reduces leakage current)

**Usage:**
```cpp
// Before entering deep sleep
powerMgr.powerDownI2C(&Wire1);  // For STEMMA QT (Wire1)
// or
powerMgr.powerDownI2C(&Wire);   // For default I2C (Wire)
```

**Power Savings:**
- **Without power down**: Sensors stay powered, I2C pins active (~0.5-2mA)
- **With power down**: Minimal leakage current (~10-50µA)
- **Estimated savings**: 1.5-2mA during sleep

**Note:** The I2C bus will be reinitialized automatically when you call `Wire1.begin()` again after waking from sleep (which happens in `initializeSensor()`).

### Additional Power Saving Tips

1. **Reduce WiFi transmission power** (if signal is strong):
   ```cpp
   WiFi.setTxPower(WIFI_POWER_11dBm);  // Reduce from default 19.5dBm
   ```

2. **Increase sleep duration** for less frequent readings:
   ```cpp
   #define SLEEP_DURATION_SECONDS 600  // 10 minutes instead of 5
   ```

3. **Disconnect WiFi before measurements** (if you only need to publish occasionally):
   ```cpp
   // Take multiple readings, then connect once to publish batch
   ```

### Power Consumption Estimates

**ESP32-S3 Power Draw:**
- Active with WiFi: ~100-160mA
- Active without WiFi: ~40-80mA
- Deep sleep: ~10-150µA (depending on what's enabled)
- Deep sleep + I2C powered down: ~10-50µA

**Typical cycle (5 min intervals):**
- Wake + read sensor: 2-3 seconds @ 40mA = ~30mAh
- WiFi connect + publish: 3-5 seconds @ 120mA = ~150mAh
- Deep sleep: 295 seconds @ 0.05mA = ~4mAh
- **Total per cycle: ~184mAh**

**Battery Life Estimation:**
- 1000mAh battery: ~5-6 days
- 2000mAh battery: ~10-12 days
- 6000mAh (4xAA): ~30-40 days

## Remote Logging (No USB Required!)

### Option 1: Log to Adafruit IO (Recommended)

**Setup:**
1. Update your code:
   ```cpp
   #define REMOTE_DEBUG true  // Enable remote logging
   ```

2. In setup():
   ```cpp
   #if REMOTE_DEBUG
   RemoteLogger::begin(logFeed);
   #endif
   ```

3. Use in your code:
   ```cpp
   REMOTE_LOG("Sensor read: " + String(temperature) + "F");
   REMOTE_LOG("Battery: " + String(voltage) + "V");
   ```

**Features:**
- Logs are buffered and sent in batches (every 5 seconds or 500 chars)
- View logs in real-time on Adafruit IO dashboard
- No USB cable needed!
- Works anywhere with WiFi

**Viewing Logs:**
1. Go to io.adafruit.com
2. Navigate to your group (e.g., "esp32-weather")
3. Open the "debug-log" feed
4. See timestamped messages!

**Example Output in Adafruit IO:**
```
0s: ESP32 Weather Logger started
2s: Sensor read: 72.5F
2s: Battery: 3.85V
5s: WiFi connected
7s: Publishing data
10s: Cycle complete, entering sleep
```

### Option 2: Bluetooth Serial (For Local Debugging)

For debugging without WiFi, you can use Bluetooth Serial:

```cpp
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

void setup() {
  SerialBT.begin("ESP32-Weather");  // Bluetooth name
  SerialBT.println("Started!");
}

void loop() {
  SerialBT.println("Temp: " + String(temp));
  // ... rest of code
}
```

**Usage:**
1. Upload code to ESP32
2. Pair your phone/computer with "ESP32-Weather"
3. Use a Bluetooth Serial terminal app (e.g., "Serial Bluetooth Terminal" on Android)
4. View debug output wirelessly!

**Note:** Bluetooth uses ~20-40mA, so disable it during deep sleep.

### Option 3: Syslog Server (Advanced)

For more sophisticated logging:

```cpp
#include <Syslog.h>

Syslog syslog(wifiClient, "192.168.1.100", 514, "ESP32", "Weather");

void setup() {
  syslog.log(LOG_INFO, "Started");
}
```

Set up a syslog server on your network (e.g., using `rsyslog` on Linux) to collect logs.

## Comparing Options

| Method | Power Use | Range | Setup | Best For |
|--------|-----------|-------|-------|----------|
| USB Serial | 0mA extra | Cable length | None | Development |
| Adafruit IO | WiFi needed | Internet | Easy | Remote monitoring |
| Bluetooth | 20-40mA | 10-30m | Easy | Local debugging |
| Syslog | WiFi needed | LAN | Medium | Advanced logging |

## Best Practices

### For Development:
```cpp
#define DEBUG true
#define REMOTE_DEBUG false
// Use USB Serial
```

### For Deployment (Low Power):
```cpp
#define DEBUG false
#define REMOTE_DEBUG false
// No logging, maximum battery life
```

### For Deployment (With Monitoring):
```cpp
#define DEBUG false
#define REMOTE_DEBUG true
// Remote logging only for errors
REMOTE_LOG("ERROR: " + errorMsg);
```

### Selective Logging:
```cpp
// Only log important events to save bandwidth
if (error) {
  REMOTE_LOG("ERROR: Sensor read failed");
}
if (batteryVoltage < 3.3) {
  REMOTE_LOG("WARNING: Low battery - " + String(batteryVoltage) + "V");
}
```

## Troubleshooting

**Remote logs not appearing:**
- Check WiFi is connected before logging
- Verify feed name is correct
- Call `RemoteLogger::flush()` before sleep
- Check Adafruit IO rate limits (30 data points/minute)

**Battery draining too fast:**
- Disable remote logging if not needed
- Increase sleep duration
- Verify I2C power down is working: `powerMgr.powerDownI2C(&Wire1);`
- Check for battery leakage in other components

**Logs are delayed:**
- Normal! Logs are batched for efficiency
- Force immediate publish: `RemoteLogger::flush()`
- Reduce `PUBLISH_INTERVAL` in library (default 5 seconds)

## Example: Minimal Power Configuration

```cpp
#define DEBUG false           // No USB serial
#define REMOTE_DEBUG false    // No remote logging
#define SLEEP_DURATION_SECONDS 600  // 10 minute intervals

void loop() {
  // ... read sensors, publish data ...
  
  // Power down everything before sleep
  wifiMgr.disconnect();
  powerMgr.powerDownI2C(&Wire1);
  watchdog.end();
  
  // Deep sleep
  powerMgr.enterDeepSleep(SLEEP_DURATION_SECONDS);
}
```

This configuration should give you the longest possible battery life!
