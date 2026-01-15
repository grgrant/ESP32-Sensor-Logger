/*
 * ESP32-S3 Temperature/Humidity Logger with Adafruit IO
 *
 * This is your weather logger using the ESP32_IoT_Utils library.
 * 
 * Hardware:
 * - Adafruit QtPy ESP32-S3
 * - HDC302x sensor (via STEMMA QT on Wire1)
 * - BFF Backpack with battery sensor on A2
 */

#include "/Users/bob/.secrets.h"
#include <Wire.h>
#include <ESP32_IoT_Utils.h>
#include <AdafruitIO_WiFi.h>
#include <Adafruit_HDC302x.h>

// ===================== Configuration =====================
// Debug output configuration (can enable multiple simultaneously)
#define ENABLE_SERIAL_DEBUG true    // USB Serial output
#define ENABLE_REMOTE_DEBUG true   // Adafruit IO logging (set true after testing)
#define ENABLE_SYSLOG_DEBUG false   // Syslog server logging

// Syslog server configuration (only used if ENABLE_SYSLOG_DEBUG is true)
#define SYSLOG_SERVER_IP 192, 168, 1, 100  // Change to your syslog server IP
#define SYSLOG_SERVER_PORT 514
#define SYSLOG_HOSTNAME "ESP32-Weather"

// Other configuration
#define SLEEP_DURATION_SECONDS 300  // 5 minutes between readings
#define BATTERY_PIN A2
#define BATTERY_VOLTAGE_DIVIDER 2.0
#define WATCHDOG_TIMEOUT_SECONDS 60
#define WIFI_TIMEOUT_MS 20000
#define AIO_GROUP "esp32-weather"

// ===================== Adafruit IO Setup =====================
AdafruitIO_WiFi io(ADAFRUIT_AIO_USERNAME, ADAFRUIT_AIO_KEY, WIFI_SSID, WIFI_PASSWORD);

AdafruitIO_Feed *tempFeed = io.feed(AIO_GROUP ".temperature");
AdafruitIO_Feed *humidityFeed = io.feed(AIO_GROUP ".humidity");
AdafruitIO_Feed *batteryFeed = io.feed(AIO_GROUP ".battery");

#if ENABLE_REMOTE_DEBUG
AdafruitIO_Feed *logFeed = io.feed(AIO_GROUP ".debug-log");
#endif

// ===================== Sensor Setup =====================
Adafruit_HDC302x hdc;

// ===================== Utility Objects =====================
PowerManager powerMgr(BATTERY_PIN, BATTERY_VOLTAGE_DIVIDER);
WiFiManager wifiMgr(&io, WIFI_TIMEOUT_MS);
WatchdogManager watchdog(WATCHDOG_TIMEOUT_SECONDS);
DataPublisher publisher;

// ===================== Sensor Functions =====================
bool initializeSensor() {
  DEBUG_PRINTLN("Initializing HDC302x sensor on Wire1 (STEMMA QT)...");
  
  Wire1.begin();
  
  if (!hdc.begin(0x44, &Wire1)) {
    DEBUG_PRINTLN("HDC302x sensor not found on Wire1!");
    return false;
  }

  DEBUG_PRINTLN("HDC302x sensor initialized!");
  return true;
}

bool readSensor(float &tempF, float &humidity) {
  DEBUG_PRINTLN("Reading sensor...");
  
  double tempC = 0.0;
  double rh = 0.0;
  
  hdc.readTemperatureHumidityOnDemand(tempC, rh, TRIGGERMODE_LP0);
  
  if (isnan(tempC) || isnan(rh)) {
    DEBUG_PRINTLN("Invalid sensor data!");
    return false;
  }

  // Convert Celsius to Fahrenheit
  tempF = (tempC * 9.0 / 5.0) + 32.0;
  humidity = rh;

  DEBUG_PRINT("Temperature: ");
  DEBUG_PRINT(tempF);
  DEBUG_PRINTLN(" °F");
  DEBUG_PRINT("Humidity: ");
  DEBUG_PRINT(humidity);
  DEBUG_PRINTLN(" %");

  return true;
}

// ===================== Setup Function =====================
void setup() {
  // Initialize Serial first (even if not using it for debug)
  Serial.begin(115200);
  delay(1000);  // Give USB time to enumerate
  
  // Wait for serial port if using Serial debug
  #if ENABLE_SERIAL_DEBUG
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime < 5000)) {
    delay(100);
  }
  delay(500);
  #endif
  
  // Initialize Debug Logger (RUNTIME configuration!)
  // Note: Remote logging won't work until WiFi connects and feed is set
  DebugLogger::begin(ENABLE_SERIAL_DEBUG, false, ENABLE_SYSLOG_DEBUG);  // Remote disabled initially
  
  #if ENABLE_SYSLOG_DEBUG
  DebugLogger::setSyslogServer(IPAddress(SYSLOG_SERVER_IP), SYSLOG_SERVER_PORT, SYSLOG_HOSTNAME);
  #endif
  
  DEBUG_PRINTLN("\n=== ESP32-S3 Weather Logger Starting ===");
  DEBUG_PRINTLN("Note: ESP32-S3 has BLE only (no Bluetooth Classic Serial)");
  
  // Initialize sensor BEFORE watchdog
  if (!initializeSensor()) {
    DEBUG_PRINTLN("FATAL: Sensor initialization failed");
    DEBUG_FLUSH();
    delay(1000);
    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SECONDS * 1000000ULL);
    esp_deep_sleep_start();
  }

  DEBUG_PRINTLN("Sensor initialized OK");
  
  // Display memory information
  DEBUG_PRINTLN("\n--- Memory Information ---");
  DEBUG_PRINT("Chip Model: ");
  DEBUG_PRINTLN(ESP.getChipModel());
  DEBUG_PRINT("Chip Revision: ");
  DEBUG_PRINTLN(ESP.getChipRevision());
  DEBUG_PRINT("CPU Frequency: ");
  DEBUG_PRINT(ESP.getCpuFreqMHz());
  DEBUG_PRINTLN(" MHz");
  
  // Flash Memory
  DEBUG_PRINTLN("\nFlash Memory:");
  DEBUG_PRINT("  Total: ");
  DEBUG_PRINT(ESP.getFlashChipSize() / 1024);
  DEBUG_PRINTLN(" KB");
  DEBUG_PRINT("  Sketch Size: ");
  DEBUG_PRINT(ESP.getSketchSize() / 1024);
  DEBUG_PRINTLN(" KB");
  DEBUG_PRINT("  Free Sketch Space: ");
  DEBUG_PRINT(ESP.getFreeSketchSpace() / 1024);
  DEBUG_PRINTLN(" KB");
  
  // Heap Memory (RAM)
  DEBUG_PRINTLN("\nHeap Memory (RAM):");
  DEBUG_PRINT("  Total: ");
  DEBUG_PRINT(ESP.getHeapSize() / 1024);
  DEBUG_PRINTLN(" KB");
  DEBUG_PRINT("  Free: ");
  DEBUG_PRINT(ESP.getFreeHeap() / 1024);
  DEBUG_PRINTLN(" KB");
  DEBUG_PRINT("  Used: ");
  DEBUG_PRINT((ESP.getHeapSize() - ESP.getFreeHeap()) / 1024);
  DEBUG_PRINTLN(" KB");
  
  // PSRAM
  if (ESP.getPsramSize() > 0) {
    DEBUG_PRINTLN("\nPSRAM:");
    DEBUG_PRINT("  Total: ");
    DEBUG_PRINT(ESP.getPsramSize() / 1024);
    DEBUG_PRINTLN(" KB");
    DEBUG_PRINT("  Free: ");
    DEBUG_PRINT(ESP.getFreePsram() / 1024);
    DEBUG_PRINTLN(" KB");
    DEBUG_PRINT("  Used: ");
    DEBUG_PRINT((ESP.getPsramSize() - ESP.getFreePsram()) / 1024);
    DEBUG_PRINTLN(" KB");
  } else {
    DEBUG_PRINTLN("\nPSRAM: Not available");
  }
  DEBUG_PRINTLN("--- End Memory Information ---\n");

  // Initialize watchdog LAST
  DEBUG_PRINTLN("Initializing watchdog...");
  
  if (!watchdog.begin()) {
    DEBUG_PRINTLN("WARNING: Watchdog initialization failed - continuing without watchdog");
  } else {
    DEBUG_PRINTLN("Watchdog initialized successfully");
    watchdog.reset();
  }
  
  DEBUG_PRINTLN("Setup complete!\n");
  DEBUG_FLUSH();
}

// ===================== Loop Function =====================
void loop() {
  DEBUG_PRINTLN("\n=== Starting new cycle ===");
  
  watchdog.reset();

  // Read sensor data
  DEBUG_PRINTLN("Reading sensor...");
  
  float temperature, humidity;
  if (!readSensor(temperature, humidity)) {
    DEBUG_PRINTLN("ERROR: Sensor read failed!");
    DEBUG_FLUSH();
    watchdog.end();
    delay(1000);
    powerMgr.enterDeepSleep(SLEEP_DURATION_SECONDS);
  }

  DEBUG_PRINTLN("Sensor read OK");
  watchdog.reset();

  // Read battery voltage
  DEBUG_PRINTLN("Reading battery voltage...");
  
  float batteryVoltage = powerMgr.readBatteryVoltage();
  
  DEBUG_PRINTLN("Battery read OK");
  watchdog.reset();

  // Connect to Adafruit IO
  DEBUG_PRINTLN("Connecting to Adafruit IO...");
  
  if (!wifiMgr.connect()) {
    DEBUG_PRINTLN("ERROR: Connection failed!");
    DEBUG_FLUSH();
    watchdog.end();
    delay(1000);
    powerMgr.enterDeepSleep(SLEEP_DURATION_SECONDS);
  }

  DEBUG_PRINTLN("Connected successfully!");
  watchdog.reset();
  
  // Enable and configure remote debug feed AFTER WiFi connects
  #if ENABLE_REMOTE_DEBUG
  static bool remoteDebugInitialized = false;
  if (!remoteDebugInitialized) {
    DebugLogger::begin(ENABLE_SERIAL_DEBUG, true, ENABLE_SYSLOG_DEBUG);  // Enable remote
    DebugLogger::setRemoteFeed(logFeed);
    DEBUG_PRINTLN("Remote logging enabled and configured");
    remoteDebugInitialized = true;
  }
  #endif

  // Publish sensor data
  DEBUG_PRINTLN("Publishing data...");
  
  bool publishSuccess = true;
  
  DEBUG_PRINTLN("  Publishing temperature...");
  publishSuccess &= publisher.publish(tempFeed, temperature, "Temperature");
  io.run();  // Process queue to send
  delay(100);
  watchdog.reset();
  
  DEBUG_PRINTLN("  Publishing humidity...");
  publishSuccess &= publisher.publish(humidityFeed, humidity, "Humidity");
  io.run();  // Process queue to send
  delay(100);
  watchdog.reset();
  
  DEBUG_PRINTLN("  Publishing battery...");
  publishSuccess &= publisher.publish(batteryFeed, batteryVoltage, "Battery");
  io.run();  // Process queue to send
  watchdog.reset();

  if (publishSuccess) {
    DEBUG_PRINTLN("All data published successfully!");
  } else {
    DEBUG_PRINTLN("WARNING: Some data failed to publish!");
  }

  // Disconnect and sleep
  DEBUG_PRINTLN("Disconnecting...");
  
  // Flush remote debug logs before disconnecting
  DEBUG_FLUSH();
  
  // CRITICAL: Call io.run() to actually SEND the queued debug message!
  // The save() call only queues it - io.run() processes the queue
  #if ENABLE_REMOTE_DEBUG
  DEBUG_PRINTLN("Processing Adafruit IO queue to send debug logs...");
  for (int i = 0; i < 10; i++) {
    io.run();
    delay(100);  // Give time for network to send
  }
  DEBUG_PRINTLN("Debug logs should now be sent!");
  #endif
  
  wifiMgr.disconnect();
  
  DEBUG_PRINTLN("=== Cycle complete ===");
  DEBUG_PRINTLN("Powering down I2C bus...");
  
  // Power down I2C to save battery
  powerMgr.powerDownI2C(&Wire1);
  
  DEBUG_PRINTLN("Entering deep sleep...");
  
  // Remove watchdog before sleep
  watchdog.end();
  
  // Extra delay to let serial finish
  delay(500);
  
  // Enter deep sleep
  powerMgr.enterDeepSleep(SLEEP_DURATION_SECONDS);
}