/*
 * ESP32_IoT_Utils.cpp
 * 
 * Implementation of reusable utility classes for ESP32 IoT projects
 */

#include "ESP32_IoT_Utils.h"

// ===================== DebugLogger Implementation =====================
bool DebugLogger::serialEnabled = false;
bool DebugLogger::remoteEnabled = false;
bool DebugLogger::syslogEnabled = false;
AdafruitIO_Feed* DebugLogger::remoteFeed = nullptr;
String DebugLogger::remoteBuffer = "";
unsigned long DebugLogger::lastRemotePublish = 0;
WiFiUDP* DebugLogger::syslogUdp = nullptr;
IPAddress DebugLogger::syslogServer = IPAddress(0, 0, 0, 0);
uint16_t DebugLogger::syslogPort = 514;
String DebugLogger::syslogHostname = "ESP32";

void DebugLogger::begin(bool enableSerial, bool enableRemote, bool enableSyslog) {
  serialEnabled = enableSerial;
  remoteEnabled = enableRemote;
  syslogEnabled = enableSyslog;
  
  if (syslogEnabled && !syslogUdp) {
    syslogUdp = new WiFiUDP();
  }
  
  if (serialEnabled) {
    Serial.println("\n=== Debug Logger Initialized ===");
    Serial.print("Serial Debug: ");
    Serial.println(serialEnabled ? "ENABLED" : "disabled");
    Serial.print("Remote Debug: ");
    Serial.println(remoteEnabled ? "ENABLED" : "disabled");
    Serial.print("Syslog Debug: ");
    Serial.println(syslogEnabled ? "ENABLED" : "disabled");
    Serial.println("================================\n");
  }
}

void DebugLogger::setRemoteFeed(AdafruitIO_Feed* feed) {
  remoteFeed = feed;
  if (serialEnabled) {
    Serial.println("Remote debug feed configured");
  }
}

void DebugLogger::setSyslogServer(IPAddress server, uint16_t port, const char* hostname) {
  syslogServer = server;
  syslogPort = port;
  syslogHostname = String(hostname);
  
  if (serialEnabled) {
    Serial.print("Syslog server: ");
    Serial.print(server);
    Serial.print(":");
    Serial.println(port);
  }
}

void DebugLogger::print(const String& message) {
  // Serial output
  if (serialEnabled) {
    Serial.print(message);
  }
  
  // Remote logging (buffer it)
  if (remoteEnabled && remoteFeed) {
    remoteBuffer += message;
    
    // Auto-flush if buffer is large or enough time passed
    if (remoteBuffer.length() > 500 || (millis() - lastRemotePublish > REMOTE_PUBLISH_INTERVAL)) {
      flush();
    }
  }
  
  // Syslog (send full lines only, buffer partial lines)
  // Note: Syslog output happens in println()
}

void DebugLogger::print(const char* message) {
  print(String(message));
}

void DebugLogger::print(int value) {
  print(String(value));
}

void DebugLogger::print(float value) {
  print(String(value, 2));
}

void DebugLogger::print(double value) {
  print(String(value, 2));
}

void DebugLogger::println(const String& message) {
  // Serial output
  if (serialEnabled) {
    Serial.println(message);
  }
  
  // Remote logging (buffer it)
  if (remoteEnabled && remoteFeed) {
    unsigned long now = millis();
    remoteBuffer += String(now / 1000) + "s: " + message + "\n";
    
    // Auto-flush if buffer is large or enough time passed
    if (remoteBuffer.length() > 500 || (now - lastRemotePublish > REMOTE_PUBLISH_INTERVAL)) {
      flush();
    }
  }
  
  // Syslog output (send immediately - but only if WiFi is connected!)
  if (syslogEnabled && syslogUdp && syslogServer != IPAddress(0, 0, 0, 0)) {
    // Check if WiFi is connected before trying to send UDP
    if (WiFi.status() == WL_CONNECTED) {
      // RFC 3164 Syslog format: <PRI>TIMESTAMP HOSTNAME MESSAGE
      // Priority: Facility=16 (local0), Severity=6 (info) = 134
      String syslogMsg = "<134>" + syslogHostname + " ESP32: " + message;
      
      syslogUdp->beginPacket(syslogServer, syslogPort);
      syslogUdp->write((const uint8_t*)syslogMsg.c_str(), syslogMsg.length());
      syslogUdp->endPacket();
    }
    // If WiFi not connected, silently skip syslog (messages still go to Serial/Remote)
  }
}

void DebugLogger::println(const char* message) {
  println(String(message));
}

void DebugLogger::println(int value) {
  println(String(value));
}

void DebugLogger::println(float value) {
  println(String(value, 2));
}

void DebugLogger::println(double value) {
  println(String(value, 2));
}

void DebugLogger::println() {
  if (serialEnabled) {
    Serial.println();
  }
}

void DebugLogger::flush() {
  if (remoteEnabled && remoteFeed && remoteBuffer.length() > 0) {
    // Save the buffer to Adafruit IO as String object
    String messageToSend = String(remoteBuffer);
    
    if (serialEnabled) {
      Serial.print("[Flushing ");
      Serial.print(remoteBuffer.length());
      Serial.println(" bytes to Adafruit IO - queued for sending]");
    }
    
    remoteFeed->save(messageToSend);
    
    remoteBuffer = "";
    lastRemotePublish = millis();
    
    if (serialEnabled) {
      Serial.println("[Debug buffer queued - call io.run() to actually send!]");
    }
  }
}

bool DebugLogger::isEnabled() {
  return (serialEnabled || remoteEnabled || syslogEnabled);
}

// ===================== PowerManager Implementation =====================
PowerManager::PowerManager(int pin, float divider) 
  : batteryPin(pin), voltageDivider(divider) {
  pinMode(batteryPin, INPUT);
}

float PowerManager::readBatteryVoltage() {
  int rawValue = analogRead(batteryPin);
  float voltage = (rawValue / 4095.0) * 3.3 * voltageDivider;
  DEBUG_PRINT("Battery voltage: ");
  DEBUG_PRINT(voltage);
  DEBUG_PRINTLN(" V");
  return voltage;
}

void PowerManager::enterDeepSleep(uint64_t seconds) {
  DEBUG_PRINT("Entering deep sleep for ");
  DEBUG_PRINT(seconds);
  DEBUG_PRINTLN(" seconds");
  DEBUG_FLUSH();  // Make sure remote logs are sent
  
  esp_sleep_enable_timer_wakeup(seconds * 1000000ULL);
  esp_deep_sleep_start();
}

void PowerManager::powerDownI2C(TwoWire *wire) {
  DEBUG_PRINTLN("Powering down I2C bus...");
  wire->end();  // Deinitialize I2C
  
  // Set I2C pins to INPUT to minimize current draw
  #ifdef ARDUINO_ADAFRUIT_QTPY_ESP32S3
    // QtPy ESP32-S3 Wire1 pins (STEMMA QT)
    if (wire == &Wire1) {
      pinMode(SDA1, INPUT);
      pinMode(SCL1, INPUT);
    } else {
      pinMode(SDA, INPUT);
      pinMode(SCL, INPUT);
    }
  #else
    // For other boards, set default I2C pins
    pinMode(SDA, INPUT);
    pinMode(SCL, INPUT);
  #endif
}

float PowerManager::getBatteryPercentage(float voltage, float minV, float maxV) {
  if (voltage >= maxV) return 100.0;
  if (voltage <= minV) return 0.0;
  return ((voltage - minV) / (maxV - minV)) * 100.0;
}

// ===================== WiFiManager Implementation =====================
WiFiManager::WiFiManager(AdafruitIO_WiFi *client, unsigned long timeout) 
  : ioClient(client), timeoutMs(timeout) {}

bool WiFiManager::connect() {
  DEBUG_PRINT("Connecting to Adafruit IO...");

  ioClient->connect();

  unsigned long startTime = millis();
  while (ioClient->status() < AIO_CONNECTED) {
    if (millis() - startTime > timeoutMs) {
      DEBUG_PRINTLN("\nAdafruit IO connection timeout!");
      return false;
    }
    delay(500);
    DEBUG_PRINT(".");
    esp_task_wdt_reset();  // Reset watchdog during connection
  }

  DEBUG_PRINTLN("\nAdafruit IO connected!");
  return true;
}

void WiFiManager::disconnect() {
  DEBUG_PRINTLN("Disconnecting...");
  // AdafruitIO_WiFi handles disconnection internally
}

bool WiFiManager::isConnected() {
  return (ioClient->status() == AIO_CONNECTED);
}

// ===================== DataPublisher Implementation =====================
bool DataPublisher::publish(AdafruitIO_Feed *feed, float value, const char* name) {
  if (!feed) {
    DEBUG_PRINT(name);
    DEBUG_PRINTLN(" feed is null!");
    return false;
  }

  DEBUG_PRINT("Publishing ");
  DEBUG_PRINT(name);
  DEBUG_PRINT(": ");
  DEBUG_PRINTLN(value);

  feed->save(value);
  return true;
}

bool DataPublisher::publishString(AdafruitIO_Feed *feed, const char* value, const char* name) {
  if (!feed) {
    DEBUG_PRINT(name);
    DEBUG_PRINTLN(" feed is null!");
    return false;
  }

  DEBUG_PRINT("Publishing ");
  DEBUG_PRINT(name);
  DEBUG_PRINT(": ");
  DEBUG_PRINTLN(value);

  // Pass as String object to avoid type ambiguity
  feed->save(String(value));
  return true;
}

bool DataPublisher::publishInt(AdafruitIO_Feed *feed, int value, const char* name) {
  if (!feed) {
    DEBUG_PRINT(name);
    DEBUG_PRINTLN(" feed is null!");
    return false;
  }

  DEBUG_PRINT("Publishing ");
  DEBUG_PRINT(name);
  DEBUG_PRINT(": ");
  DEBUG_PRINTLN(value);

  feed->save(value);
  return true;
}

// ===================== WatchdogManager Implementation =====================
WatchdogManager::WatchdogManager(uint32_t timeout) 
  : timeoutSeconds(timeout), initialized(false) {}

bool WatchdogManager::begin() {
  // Try to deinitialize existing watchdog first
  esp_task_wdt_deinit();
  
  esp_task_wdt_config_t wdt_config = {
    .timeout_ms = timeoutSeconds * 1000,
    .idle_core_mask = 0,
    .trigger_panic = true
  };
  
  esp_err_t result = esp_task_wdt_init(&wdt_config);
  if (result != ESP_OK) {
    DEBUG_PRINT("Watchdog initialization failed with error: ");
    DEBUG_PRINTLN(result);
    return false;
  }
  
  result = esp_task_wdt_add(NULL);
  if (result != ESP_OK) {
    DEBUG_PRINT("Failed to add task to watchdog with error: ");
    DEBUG_PRINTLN(result);
    return false;
  }
  
  initialized = true;
  DEBUG_PRINTLN("Watchdog timer initialized");
  return true;
}

void WatchdogManager::reset() {
  if (initialized) {
    esp_task_wdt_reset();
  }
}

void WatchdogManager::end() {
  if (initialized) {
    esp_task_wdt_delete(NULL);
    initialized = false;
    DEBUG_PRINTLN("Watchdog timer removed");
  }
}

bool WatchdogManager::isInitialized() {
  return initialized;
}

// ===================== ErrorHandler Implementation =====================
ErrorHandler::ErrorHandler(PowerManager *pm, WatchdogManager *wdt, 
                          uint64_t sleepSeconds, uint8_t retries, 
                          uint32_t retryDelay)
  : powerMgr(pm), wdtMgr(wdt), sleepDuration(sleepSeconds), 
    maxRetries(retries), retryDelayMs(retryDelay) {}

void ErrorHandler::handleFatalError(const char* errorMsg) {
  DEBUG_PRINT("FATAL ERROR: ");
  DEBUG_PRINTLN(errorMsg);
  DEBUG_PRINTLN("Going to sleep...");
  DEBUG_FLUSH();
  
  wdtMgr->end();
  powerMgr->enterDeepSleep(sleepDuration);
}

template<typename Func>
bool ErrorHandler::retryOperation(Func operation, const char* operationName) {
  for (uint8_t attempt = 0; attempt < maxRetries; attempt++) {
    DEBUG_PRINT("Attempting ");
    DEBUG_PRINT(operationName);
    DEBUG_PRINT(" (");
    DEBUG_PRINT(attempt + 1);
    DEBUG_PRINT("/");
    DEBUG_PRINT(maxRetries);
    DEBUG_PRINTLN(")");
    
    if (operation()) {
      return true;
    }
    
    if (attempt < maxRetries - 1) {
      DEBUG_PRINT("Retry in ");
      DEBUG_PRINT(retryDelayMs);
      DEBUG_PRINTLN(" ms");
      delay(retryDelayMs);
      wdtMgr->reset();
    }
  }
  
  DEBUG_PRINT(operationName);
  DEBUG_PRINTLN(" failed after all retries");
  return false;
}

// Explicit template instantiation for common use cases
template bool ErrorHandler::retryOperation<bool(*)()>(bool(*)(), const char*);
