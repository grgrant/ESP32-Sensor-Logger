# ESP32_IoT_Utils Library

A comprehensive, reusable library for ESP32 IoT projects featuring multi-output debugging, power management, robust error handling, and seamless Adafruit IO integration.

## Features

- **DebugLogger**: Multi-output debug logging with runtime configuration
  - Serial output (USB debugging)
  - Remote logging (Adafruit IO cloud logging)
  - Syslog output (network logging to syslog servers)
  - Message buffering and automatic flushing
  - Zero overhead when disabled
  
- **PowerManager**: Battery and power management
  - Battery voltage reading with configurable voltage divider
  - Deep sleep management with automatic timer wakeup
  - I2C bus power-down for minimum sleep current
  - Battery percentage calculation
  
- **WiFiManager**: Simplified network connectivity
  - Automatic Adafruit IO connection with timeout protection
  - Connection status monitoring
  - Watchdog integration during connection attempts
  
- **DataPublisher**: Easy data publishing
  - Type-safe publishing for float, int, and string values
  - Automatic null checking
  - Debug logging of all publishes
  
- **WatchdogManager**: Hardware watchdog protection
  - Configurable timeout periods
  - Safe initialization and cleanup
  - Automatic task management
  
- **ErrorHandler**: Robust error recovery
  - Automatic retry logic with backoff
  - Fatal error handling with graceful sleep
  - Configurable retry parameters

## Installation

### Step 1: Download Library Files
Download `ESP32_IoT_Utils.h` and `ESP32_IoT_Utils.cpp` from this repository.

### Step 2: Create Library Folder
Create a folder in your Arduino libraries directory:

**Windows**: `Documents\Arduino\libraries\ESP32_IoT_Utils\`  
**Mac**: `~/Documents/Arduino/libraries/ESP32_IoT_Utils/`  
**Linux**: `~/Arduino/libraries/ESP32_IoT_Utils/`

### Step 3: Copy Files
Place both files (`ESP32_IoT_Utils.h` and `ESP32_IoT_Utils.cpp`) in the folder.

### Step 4: Restart Arduino IDE
Close and reopen Arduino IDE to load the library.

### Step 5: Verify Installation
Go to **Sketch → Include Library** and look for **ESP32_IoT_Utils** in the list.

## Required Dependencies

Install these libraries via Arduino Library Manager:
- **Adafruit IO Arduino** (handles WiFi and MQTT automatically)
- **ESP32 board support** (via Boards Manager: ESP32 by Espressif Systems)

## Quick Start Example

```cpp
#include <ESP32_IoT_Utils.h>
#include <AdafruitIO_WiFi.h>
#include "secrets.h"  // WiFi and Adafruit IO credentials

// Create Adafruit IO client
AdafruitIO_WiFi io(AIO_USERNAME, AIO_KEY, WIFI_SSID, WIFI_PASSWORD);
AdafruitIO_Feed *tempFeed = io.feed("temperature");

// Create utility objects
PowerManager powerMgr(A2, 2.0);
WatchdogManager watchdog(60);
WiFiManager wifiMgr(&io, 20000);
DataPublisher publisher;

void setup() {
  Serial.begin(115200);
  
  // Initialize debug logger (Serial only for now)
  DebugLogger::begin(true, false, false);
  
  // Initialize watchdog
  watchdog.begin();
  
  DEBUG_PRINTLN("Setup complete!");
}

void loop() {
  watchdog.reset();
  
  // Read sensor (your code here)
  float temperature = readTemperature();
  
  // Read battery
  float voltage = powerMgr.readBatteryVoltage();
  
  // Connect to Adafruit IO
  if (wifiMgr.connect()) {
    // Publish data
    publisher.publish(tempFeed, temperature, "Temperature");
    io.run();  // Process queue
    delay(100);
    
    DEBUG_FLUSH();  // Flush any remote logs
    io.run();       // Send them
  }
  
  // Clean up and sleep
  watchdog.end();
  powerMgr.enterDeepSleep(300);  // 5 minutes
}
```

## API Reference

### DebugLogger

Multi-output debug logging with runtime configuration.

#### Initialization
```cpp
// Enable/disable outputs at runtime
DebugLogger::begin(
  bool enableSerial,   // USB Serial output
  bool enableRemote,   // Adafruit IO logging
  bool enableSyslog    // Syslog server logging
);
```

#### Configuration
```cpp
// Set remote logging feed (after WiFi connects)
DebugLogger::setRemoteFeed(AdafruitIO_Feed* feed);

// Set syslog server (before calling begin)
DebugLogger::setSyslogServer(
  IPAddress server, 
  uint16_t port = 514,
  const char* hostname = "ESP32"
);
```

#### Logging Methods
```cpp
// Print without newline
DebugLogger::print(const String& message);
DebugLogger::print(const char* message);
DebugLogger::print(int value);
DebugLogger::print(float value);
DebugLogger::print(double value);

// Print with newline (also sends to syslog if enabled)
DebugLogger::println(const String& message);
DebugLogger::println(const char* message);
DebugLogger::println(int value);
DebugLogger::println(float value);
DebugLogger::println(double value);
DebugLogger::println();  // Just newline

// Flush remote buffer immediately
DebugLogger::flush();

// Check if any output is enabled
bool isEnabled = DebugLogger::isEnabled();
```

#### Convenient Macros
```cpp
DEBUG_PRINT(x)    // Converts any type to String and prints
DEBUG_PRINTLN(x)  // Converts any type to String and prints with newline
DEBUG_FLUSH()     // Flushes remote buffer
```

**Example:**
```cpp
// Configure outputs
DebugLogger::begin(true, true, false);  // Serial + Remote
DebugLogger::setRemoteFeed(logFeed);

// Use throughout your code
DEBUG_PRINTLN("Sensor initialized");
DEBUG_PRINT("Temperature: ");
DEBUG_PRINTLN(temp);
DEBUG_FLUSH();  // Send remote logs now
```

**Important Notes:**
- Remote logs are buffered (sent every 5 seconds or 500 chars)
- Call `DEBUG_FLUSH()` before critical operations or sleep
- Call `io.run()` after `DEBUG_FLUSH()` to actually send the data
- Syslog only sends when WiFi is connected (silently skips otherwise)

### PowerManager

Battery monitoring and power management.

#### Constructor
```cpp
PowerManager(
  int pin = A2,           // Battery voltage sense pin
  float divider = 2.0     // Voltage divider ratio
);
```

#### Methods
```cpp
// Read battery voltage (accounts for voltage divider)
float voltage = powerMgr.readBatteryVoltage();

// Enter deep sleep (never returns)
powerMgr.enterDeepSleep(uint64_t seconds);

// Power down I2C bus before sleep (reduces current draw)
powerMgr.powerDownI2C(TwoWire *wire = &Wire);

// Calculate battery percentage
float percent = powerMgr.getBatteryPercentage(
  float voltage, 
  float minV = 3.0,  // Empty voltage
  float maxV = 4.2   // Full voltage
);
```

**Example:**
```cpp
PowerManager powerMgr(A2, 2.0);

// Read battery
float voltage = powerMgr.readBatteryVoltage();
float percent = powerMgr.getBatteryPercentage(voltage, 3.2, 4.2);

DEBUG_PRINT("Battery: ");
DEBUG_PRINT(voltage);
DEBUG_PRINT("V (");
DEBUG_PRINT(percent);
DEBUG_PRINTLN("%)");

// Before sleep
powerMgr.powerDownI2C(&Wire1);  // STEMMA QT
powerMgr.enterDeepSleep(300);   // 5 minutes
```

### WiFiManager

Simplified Adafruit IO connection management.

#### Constructor
```cpp
WiFiManager(
  AdafruitIO_WiFi *client,
  unsigned long timeout = 20000  // Connection timeout in ms
);
```

#### Methods
```cpp
// Connect to Adafruit IO (handles WiFi automatically)
bool success = wifiMgr.connect();

// Disconnect
wifiMgr.disconnect();

// Check connection status
bool connected = wifiMgr.isConnected();
```

**Example:**
```cpp
AdafruitIO_WiFi io(USERNAME, KEY, SSID, PASSWORD);
WiFiManager wifiMgr(&io, 20000);  // 20 second timeout

if (wifiMgr.connect()) {
  DEBUG_PRINTLN("Connected!");
  // Publish data...
} else {
  DEBUG_PRINTLN("Connection failed!");
  // Handle error...
}
```

**Note:** Automatically resets watchdog during connection attempts.

### DataPublisher

Type-safe data publishing to Adafruit IO feeds.

#### Methods
```cpp
// Publish float value
bool success = publisher.publish(
  AdafruitIO_Feed *feed,
  float value,
  const char* name = "Data"  // For debug messages
);

// Publish string value
bool success = publisher.publishString(
  AdafruitIO_Feed *feed,
  const char* value,
  const char* name = "Data"
);

// Publish integer value
bool success = publisher.publishInt(
  AdafruitIO_Feed *feed,
  int value,
  const char* name = "Data"
);
```

**Example:**
```cpp
DataPublisher publisher;

publisher.publish(tempFeed, 72.5, "Temperature");
io.run();  // Process queue
delay(100);

publisher.publishString(statusFeed, "OK", "Status");
io.run();
delay(100);

publisher.publishInt(countFeed, 42, "Count");
io.run();
```

**Best Practices:**
- Call `io.run()` after each publish
- Add small delay between publishes (100-500ms)
- Returns `false` if feed is null

### WatchdogManager

Hardware watchdog timer management for crash protection.

#### Constructor
```cpp
WatchdogManager(
  uint32_t timeout = 60  // Timeout in seconds
);
```

#### Methods
```cpp
// Initialize watchdog
bool success = watchdog.begin();

// Reset watchdog (call frequently!)
watchdog.reset();

// Remove watchdog (before sleep)
watchdog.end();

// Check if initialized
bool initialized = watchdog.isInitialized();
```

**Example:**
```cpp
WatchdogManager watchdog(60);  // 60 second timeout

void setup() {
  if (!watchdog.begin()) {
    DEBUG_PRINTLN("Watchdog init failed!");
  }
}

void loop() {
  watchdog.reset();  // Reset at start of loop
  
  // Do work...
  readSensor();
  watchdog.reset();  // Reset after long operations
  
  publishData();
  watchdog.reset();
  
  // Before sleep
  watchdog.end();
  powerMgr.enterDeepSleep(300);
}
```

**Important:**
- Call `reset()` more frequently than the timeout period
- Call `reset()` after any long-running operation
- Always call `end()` before deep sleep
- Device will reset if watchdog times out (this is intentional!)

### ErrorHandler

Automatic retry logic and fatal error management.

#### Constructor
```cpp
ErrorHandler(
  PowerManager *pm,
  WatchdogManager *wdt,
  uint64_t sleepSeconds = 300,   // Sleep duration on fatal error
  uint8_t retries = 3,            // Number of retry attempts
  uint32_t retryDelay = 2000      // Delay between retries (ms)
);
```

#### Methods
```cpp
// Handle fatal error (logs and goes to sleep)
errorHandler.handleFatalError(const char* errorMsg);

// Retry an operation with automatic backoff
bool success = errorHandler.retryOperation(
  operation,      // Lambda or function pointer returning bool
  operationName   // Name for debug logging
);
```

**Example:**
```cpp
ErrorHandler errorHandler(&powerMgr, &watchdog, 300, 3, 2000);

// Fatal error example
if (!initializeSensor()) {
  errorHandler.handleFatalError("Sensor init failed");
  // Never returns - device goes to sleep
}

// Retry example
bool success = errorHandler.retryOperation(
  []() { return wifiMgr.connect(); },
  "WiFi Connection"
);

if (!success) {
  errorHandler.handleFatalError("WiFi failed after retries");
}
```

## Complete Example: Weather Station

```cpp
#include <ESP32_IoT_Utils.h>
#include <AdafruitIO_WiFi.h>
#include <Adafruit_HDC302x.h>
#include "secrets.h"

// Adafruit IO setup
AdafruitIO_WiFi io(AIO_USERNAME, AIO_KEY, WIFI_SSID, WIFI_PASSWORD);
AdafruitIO_Feed *tempFeed = io.feed("weather.temperature");
AdafruitIO_Feed *humidityFeed = io.feed("weather.humidity");
AdafruitIO_Feed *batteryFeed = io.feed("weather.battery");
AdafruitIO_Feed *logFeed = io.feed("weather.debug-log");

// Sensor
Adafruit_HDC302x hdc;

// Utilities
PowerManager powerMgr(A2, 2.0);
WatchdogManager watchdog(60);
WiFiManager wifiMgr(&io, 20000);
DataPublisher publisher;
ErrorHandler errorHandler(&powerMgr, &watchdog);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize debug (Serial only initially)
  DebugLogger::begin(true, false, false);
  
  // Initialize sensor
  Wire1.begin();
  if (!hdc.begin(0x44, &Wire1)) {
    errorHandler.handleFatalError("Sensor init failed");
  }
  
  // Initialize watchdog
  watchdog.begin();
  
  DEBUG_PRINTLN("Setup complete!");
}

void loop() {
  watchdog.reset();
  
  // Read sensor
  double tempC, humidity;
  hdc.readTemperatureHumidityOnDemand(tempC, humidity, TRIGGERMODE_LP0);
  float tempF = (tempC * 9.0 / 5.0) + 32.0;
  
  DEBUG_PRINT("Temp: ");
  DEBUG_PRINT(tempF);
  DEBUG_PRINTLN(" °F");
  
  watchdog.reset();
  
  // Read battery
  float voltage = powerMgr.readBatteryVoltage();
  
  // Connect with retry
  bool connected = errorHandler.retryOperation(
    []() { return wifiMgr.connect(); },
    "WiFi Connection"
  );
  
  if (!connected) {
    errorHandler.handleFatalError("Connection failed");
  }
  
  // Enable remote logging after WiFi connects
  static bool remoteInit = false;
  if (!remoteInit) {
    DebugLogger::begin(true, true, false);  // Enable remote
    DebugLogger::setRemoteFeed(logFeed);
    remoteInit = true;
  }
  
  watchdog.reset();
  
  // Publish data
  publisher.publish(tempFeed, tempF, "Temperature");
  io.run();
  delay(100);
  
  publisher.publish(humidityFeed, humidity, "Humidity");
  io.run();
  delay(100);
  
  publisher.publish(batteryFeed, voltage, "Battery");
  io.run();
  
  watchdog.reset();
  
  // Flush logs and disconnect
  DEBUG_FLUSH();
  for (int i = 0; i < 10; i++) {
    io.run();
    delay(100);
  }
  
  wifiMgr.disconnect();
  
  // Power down and sleep
  DEBUG_PRINTLN("Entering sleep...");
  powerMgr.powerDownI2C(&Wire1);
  watchdog.end();
  delay(500);
  
  powerMgr.enterDeepSleep(300);  // 5 minutes
}
```

## Tips and Best Practices

### Debug Logging
1. **Use runtime configuration**: Enable/disable outputs without recompiling
2. **Flush before critical operations**: Always call `DEBUG_FLUSH()` before sleep or reset
3. **Call io.run() after flush**: Remote logs won't send without processing the queue
4. **Use meaningful names**: Help future-you understand what went wrong

### Power Management
1. **Always power down I2C**: Call `powerDownI2C()` before sleep
2. **Remove watchdog before sleep**: Call `watchdog.end()` 
3. **Disable unnecessary debug**: Turn off remote/syslog in production
4. **Increase sleep intervals**: Longer sleep = better battery life

### Watchdog
1. **Call reset() frequently**: More is better than too few
2. **Increase timeout if needed**: Better than random resets
3. **Log before long operations**: So you know where it hung

### Publishing
1. **Always call io.run()**: After each publish to process the queue
2. **Add delays between publishes**: Gives network time to send
3. **Check return values**: Handle failures gracefully
4. **Batch when possible**: Group related data together

### Error Handling
1. **Use retry logic**: Many errors are transient
2. **Log everything**: Especially in battery-powered deployments
3. **Fail gracefully**: Go to sleep rather than hanging
4. **Test failure modes**: Disconnect WiFi, unplug sensors, etc.

## Troubleshooting

**Remote logs not appearing**
- Ensure WiFi connected before enabling remote logging
- Call `DEBUG_FLUSH()` before sleep
- Call `io.run()` multiple times after flush to send data
- Check Adafruit IO rate limits (30/minute on free tier)

**Watchdog keeps resetting**
- Add more `watchdog.reset()` calls
- Increase timeout period
- Check for infinite loops or blocking operations

**High power consumption**
- Verify `powerDownI2C()` is called
- Disable remote/syslog logging
- Increase sleep duration
- Check sensor power-down

**Connection fails**
- Increase WiFi timeout
- Check WiFi credentials
- Verify Adafruit IO username/key
- Check signal strength

**Compilation errors**
- Install Adafruit IO Arduino library
- Update ESP32 board support
- Check library is in correct folder

## Version History

**1.0.0** (Current)
- Multi-output debug logging (Serial, Remote, Syslog)
- WiFi connection check for syslog (prevents crashes)
- Remote logging buffer management
- Power management with I2C power-down
- Watchdog timer support
- Error handling with retry logic
- Data publishing for multiple types

## License

MIT License - Free to use and modify!

## Contributing

Found a bug? Have an improvement? Open an issue or pull request!

## Support

For questions and support, refer to the main repository README or open an issue.
