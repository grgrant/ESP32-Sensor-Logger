/*
 * ESP32_IoT_Utils.h
 * 
 * Reusable utility classes for ESP32 IoT projects with Adafruit IO
 * 
 * Installation:
 * 1. Create folder: Documents/Arduino/libraries/ESP32_IoT_Utils/
 * 2. Place ESP32_IoT_Utils.h and ESP32_IoT_Utils.cpp in that folder
 * 3. Restart Arduino IDE
 * 4. Include with: #include <ESP32_IoT_Utils.h>
 * 
 * Author: Created for ESP32 IoT Projects
 * License: MIT
 */

#ifndef ESP32_IOT_UTILS_H
#define ESP32_IOT_UTILS_H

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <AdafruitIO_WiFi.h>
#include <WiFiUdp.h>
#include <esp_sleep.h>
#include <esp_task_wdt.h>

// ===================== Debug Logger Class =====================
class DebugLogger {
private:
  static bool serialEnabled;
  static bool remoteEnabled;
  static bool syslogEnabled;
  static AdafruitIO_Feed* remoteFeed;
  static String remoteBuffer;
  static unsigned long lastRemotePublish;
  static const unsigned long REMOTE_PUBLISH_INTERVAL = 5000;
  static WiFiUDP* syslogUdp;
  static IPAddress syslogServer;
  static uint16_t syslogPort;
  static String syslogHostname;

public:
  // Initialize debug outputs
  static void begin(bool enableSerial = true, bool enableRemote = false, bool enableSyslog = false);
  
  // Set remote logging feed
  static void setRemoteFeed(AdafruitIO_Feed* feed);
  
  // Set syslog server
  static void setSyslogServer(IPAddress server, uint16_t port = 514, const char* hostname = "ESP32");
  
  // Print without newline
  static void print(const String& message);
  static void print(const char* message);
  static void print(int value);
  static void print(float value);
  static void print(double value);
  
  // Print with newline
  static void println(const String& message);
  static void println(const char* message);
  static void println(int value);
  static void println(float value);
  static void println(double value);
  static void println();  // Just newline
  
  // Flush remote buffer immediately
  static void flush();
  
  // Check if any output is enabled
  static bool isEnabled();
};

// Convenient macros that work at runtime (not compile time!)
// These automatically convert any type to String
#define DEBUG_PRINT(x) DebugLogger::print(String(x))
#define DEBUG_PRINTLN(x) DebugLogger::println(String(x))
#define DEBUG_FLUSH() DebugLogger::flush()

// ===================== Power Management Class =====================
class PowerManager {
private:
  int batteryPin;
  float voltageDivider;

public:
  // Constructor
  PowerManager(int pin = A2, float divider = 2.0);
  
  // Read battery voltage
  float readBatteryVoltage();
  
  // Enter deep sleep for specified seconds
  void enterDeepSleep(uint64_t seconds);
  
  // Power down I2C bus to save power (call before sleep)
  void powerDownI2C(TwoWire *wire = &Wire);
  
  // Get battery percentage (optional, requires calibration)
  float getBatteryPercentage(float voltage, float minV = 3.0, float maxV = 4.2);
};

// ===================== WiFi Manager Class =====================
class WiFiManager {
private:
  AdafruitIO_WiFi *ioClient;
  unsigned long timeoutMs;

public:
  // Constructor
  WiFiManager(AdafruitIO_WiFi *client, unsigned long timeout = 20000);
  
  // Connect to Adafruit IO (handles WiFi automatically)
  bool connect();
  
  // Disconnect
  void disconnect();
  
  // Check if connected
  bool isConnected();
};

// ===================== Data Publisher Class =====================
class DataPublisher {
public:
  // Publish a float value to a feed
  bool publish(AdafruitIO_Feed *feed, float value, const char* name = "Data");
  
  // Publish a string value to a feed
  bool publishString(AdafruitIO_Feed *feed, const char* value, const char* name = "Data");
  
  // Publish an integer value to a feed
  bool publishInt(AdafruitIO_Feed *feed, int value, const char* name = "Data");
};

// ===================== Watchdog Timer Manager Class =====================
class WatchdogManager {
private:
  uint32_t timeoutSeconds;
  bool initialized;

public:
  // Constructor
  WatchdogManager(uint32_t timeout = 60);
  
  // Initialize watchdog timer
  bool begin();
  
  // Reset watchdog timer (call frequently to prevent timeout)
  void reset();
  
  // Remove watchdog timer (call before deep sleep)
  void end();
  
  // Check if initialized
  bool isInitialized();
};

// ===================== Error Handler Class =====================
class ErrorHandler {
private:
  uint8_t maxRetries;
  uint32_t retryDelayMs;
  PowerManager *powerMgr;
  WatchdogManager *wdtMgr;
  uint64_t sleepDuration;

public:
  // Constructor
  ErrorHandler(PowerManager *pm, WatchdogManager *wdt, 
               uint64_t sleepSeconds = 300, uint8_t retries = 3, 
               uint32_t retryDelay = 2000);
  
  // Handle fatal error (goes to sleep)
  void handleFatalError(const char* errorMsg);
  
  // Retry an operation with automatic retry logic
  template<typename Func>
  bool retryOperation(Func operation, const char* operationName);
};

#endif // ESP32_IOT_UTILS_H
