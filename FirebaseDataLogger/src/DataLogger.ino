/*
 * Firebase RTDB Data Logger - Contoh Aplikasi
 * 
 * Library yang digunakan: Firebase ESP8266 and ESP32 oleh Mobizt
 * Install via Library Manager: Cari "Firebase ESP8266 and ESP32"
 * 
 * Hardware yang didukung:
 * - ESP8266 (NodeMCU, Wemos D1 Mini, dll)
 * - ESP32
 * 
 * Sensor: DHT11 atau DHT22
 * 
 * Wiring:
 * DHT11/DHT22 to ESP:
 * - VCC  → 3.3V
 * - GND  → GND
 * - DATA → GPIO4 (D2 pada NodeMCU)
 * - (Opsional) 10K pull-up resistor antara VCC dan DATA
 * 
 * LED Status (opsional):
 * - LED_BUILTIN → Indikator status
 *   - Blink cepat: Connecting WiFi
 *   - Blink lambat: Connected, waiting
 *   - ON: Sending data
 *   - OFF: Idle
 */

// ==================== KONFIGURASI ====================

// Ganti dengan kredensial WiFi Anda
#define WIFI_SSID "NAMA_WIFI_ANDA"
#define WIFI_PASSWORD "PASSWORD_WIFI_ANDA"

// Ganti dengan kredensial Firebase Anda
#define FIREBASE_HOST "https://YOUR_PROJECT_ID.firebaseio.com"  // Tanpa trailing slash
#define FIREBASE_API_KEY "YOUR_API_KEY"  // Dari Firebase Project Settings

// Database path
#define DATABASE_PATH "/sensor_data"

// Interval pengiriman data (dalam milidetik)
#define DATA_INTERVAL 10000  // 10 detik

// Pin konfigurasi
#define DHT_PIN 4      // GPIO4 = D2 pada NodeMCU
#define LED_PIN LED_BUILTIN  // LED built-in untuk status

// Tipe sensor (pilih salah satu)
#define DHT_TYPE DHT11
// #define DHT_TYPE DHT22

// ==================== LIBRARY INCLUDES ====================

#include <WiFi.h>              // Untuk ESP32
// #include <ESP8266WiFi.h>    // Untuk ESP8266 (uncomment jika pakai ESP8266)

#include <Firebase_ESP_Client.h>

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#include <DHT.h>
#include <DHT_U.h>

// ==================== GLOBAL VARIABLES ====================

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// DHT sensor
DHT dht(DHT_PIN, DHT_TYPE);

// Variables untuk data
float temperature = 0.0;
float humidity = 0.0;
unsigned long lastSendTime = 0;
bool wifiConnected = false;

// Counter untuk reconnect
int wifiReconnectAttempts = 0;
const int MAX_RECONNECT_ATTEMPTS = 10;

// ==================== FUNCTION DECLARATIONS ====================

void connectToWiFi();
void readSensorData();
void sendToFirebase();
String getCurrentTimestamp();
String getCurrentDate();
String getCurrentTime();
void blinkLED(int count, int interval);
void printDebugInfo();

// ==================== SETUP ====================

void setup() {
  // Init Serial
  Serial.begin(115200);
  delay(1000);
  
  Serial.println();
  Serial.println("========================================");
  Serial.println("  Firebase RTDB Data Logger");
  Serial.println("========================================");
  Serial.println();
  
  // Init LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // LED OFF (active low)
  
  // Blink startup
  blinkLED(3, 200);
  
  // Init DHT sensor
  Serial.println("[INFO] Initializing DHT sensor...");
  dht.begin();
  delay(1000);
  
  // Check if sensor is detected
  if (isnan(dht.readTemperature())) {
    Serial.println("[ERROR] DHT sensor not detected! Check wiring.");
    blinkLED(5, 100);  // Error blink
  } else {
    Serial.println("[INFO] DHT sensor initialized successfully.");
  }
  
  // Setup Firebase
  Serial.println("[INFO] Configuring Firebase...");
  config.host = FIREBASE_HOST;
  config.api_key = FIREBASE_API_KEY;
  
  // Assign the callback function for the long running token generation task
  config.token_status_callback = tokenStatusCallback;
  
  // Init Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  // Set buffer size
  #ifdef ESP32
    fbdo.setBSSLBufferSize(4096, 1024);
  #endif
  
  Serial.println("[INFO] Firebase configured.");
  Serial.println();
  
  // Connect to WiFi
  Serial.println("[INFO] Connecting to WiFi...");
  connectToWiFi();
  
  Serial.println();
  Serial.println("[INFO] Setup completed!");
  Serial.println("----------------------------------------");
  Serial.println();
}

// ==================== MAIN LOOP ====================

void loop() {
  // Check WiFi connection
  if (!wifiConnected && WiFi.status() != WL_CONNECTED) {
    Serial.println("[WARNING] WiFi disconnected. Reconnecting...");
    connectToWiFi();
  }
  
  // Send data if interval reached and WiFi connected
  if (wifiConnected && (millis() - lastSendTime >= DATA_INTERVAL)) {
    lastSendTime = millis();
    
    Serial.println();
    Serial.println("----------------------------------------");
    Serial.println("[INFO] Reading sensor data...");
    
    // Read sensor
    readSensorData();
    
    // Send to Firebase
    Serial.println("[INFO] Sending data to Firebase...");
    digitalWrite(LED_PIN, LOW);  // LED ON
    sendToFirebase();
    digitalWrite(LED_PIN, HIGH);  // LED OFF
    
    // Print debug info
    printDebugInfo();
  }
  
  // Small delay to prevent watchdog reset
  delay(100);
}

// ==================== FUNCTION IMPLEMENTATIONS ====================

/**
 * Connect to WiFi network
 */
void connectToWiFi() {
  Serial.print("[INFO] Connecting to ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Blink fast while connecting
  int blinkCount = 0;
  unsigned long startAttemptTime = millis();
  
  while (WiFi.status() != WL_CONNECTED && 
         millis() - startAttemptTime < 30000 && 
         blinkCount < 30) {
    delay(500);
    Serial.print(".");
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));  // Toggle LED
    blinkCount++;
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    wifiReconnectAttempts = 0;
    Serial.println("[SUCCESS] WiFi connected!");
    Serial.print("[INFO] IP Address: ");
    Serial.println(WiFi.localIP());
    
    // Blink success
    blinkLED(2, 300);
  } else {
    wifiConnected = false;
    wifiReconnectAttempts++;
    Serial.println("[ERROR] WiFi connection failed!");
    
    if (wifiReconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
      Serial.println("[CRITICAL] Max reconnect attempts reached. Restarting...");
      delay(2000);
      ESP.restart();
    }
    
    // Blink error
    blinkLED(5, 100);
  }
}

/**
 * Read temperature and humidity from DHT sensor
 */
void readSensorData() {
  // Read temperature in Celsius
  temperature = dht.readTemperature();
  
  // Read humidity
  humidity = dht.readHumidity();
  
  // Check if reads failed
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("[ERROR] Failed to read from DHT sensor!");
    temperature = -999.0;  // Error value
    humidity = -999.0;     // Error value
  } else {
    Serial.print("[INFO] Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");
    
    Serial.print("[INFO] Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }
}

/**
 * Send sensor data to Firebase Realtime Database
 */
void sendToFirebase() {
  String timestamp = getCurrentTimestamp();
  String date = getCurrentDate();
  String time = getCurrentTime();
  
  // Create path: /sensor_data/temperature/YYYY-MM-DD/HH_MM_SS
  String tempPath = String(DATABASE_PATH) + "/temperature/" + date + "/" + time;
  String humPath = String(DATABASE_PATH) + "/humidity/" + date + "/" + time;
  String lastUpdatePath = String(DATABASE_PATH) + "/last_update";
  
  // Prepare JSON data
  String tempJson = "{\"value\":" + String(temperature, 2) + ",\"unit\":\"C\",\"timestamp\":\"" + timestamp + "\"}";
  String humJson = "{\"value\":" + String(humidity, 2) + ",\"unit\":\"%\",\"timestamp\":\"" + timestamp + "\"}";
  
  bool success = true;
  
  // Send temperature
  Serial.print("[INFO] Writing temperature to: ");
  Serial.println(tempPath);
  
  if (Firebase.RTDB.setString(&fbdo, tempPath, tempJson)) {
    Serial.println("[SUCCESS] Temperature data sent!");
  } else {
    Serial.println("[ERROR] Failed to send temperature data!");
    Serial.print("[DEBUG] Error: ");
    Serial.println(fbdo.errorReason());
    success = false;
  }
  
  // Send humidity
  Serial.print("[INFO] Writing humidity to: ");
  Serial.println(humPath);
  
  if (Firebase.RTDB.setString(&fbdo, humPath, humJson)) {
    Serial.println("[SUCCESS] Humidity data sent!");
  } else {
    Serial.println("[ERROR] Failed to send humidity data!");
    Serial.print("[DEBUG] Error: ");
    Serial.println(fbdo.errorReason());
    success = false;
  }
  
  // Update last update timestamp
  if (Firebase.RTDB.setString(&fbdo, lastUpdatePath, timestamp)) {
    Serial.println("[SUCCESS] Last update timestamp updated!");
  } else {
    Serial.println("[ERROR] Failed to update last update timestamp!");
    success = false;
  }
  
  if (success) {
    Serial.println("[INFO] All data sent successfully!");
  } else {
    Serial.println("[WARNING] Some data failed to send.");
  }
}

/**
 * Get current timestamp in ISO format
 */
String getCurrentTimestamp() {
  // Note: For accurate timestamps, implement NTP time sync
  // This is a simple millisecond-based timestamp
  unsigned long now = millis();
  return String(now);
}

/**
 * Get current date (YYYY-MM-DD format)
 * Note: Implement NTP for real date/time
 */
String getCurrentDate() {
  // Simple placeholder - implement NTP for real dates
  return "2024-01-15";
}

/**
 * Get current time (HH_MM_SS format)
 * Note: Implement NTP for real time
 */
String getCurrentTime() {
  unsigned long seconds = (millis() / 1000) % 60;
  unsigned long minutes = ((millis() / 1000) / 60) % 60;
  unsigned long hours = ((millis() / 1000) / 60 / 60) % 24;
  
  String h = hours < 10 ? "0" + String(hours) : String(hours);
  String m = minutes < 10 ? "0" + String(minutes) : String(minutes);
  String s = seconds < 10 ? "0" + String(seconds) : String(seconds);
  
  return h + "_" + m + "_" + s;
}

/**
 * Blink LED for status indication
 */
void blinkLED(int count, int interval) {
  for (int i = 0; i < count; i++) {
    digitalWrite(LED_PIN, LOW);
    delay(interval);
    digitalWrite(LED_PIN, HIGH);
    delay(interval);
  }
}

/**
 * Print debug information
 */
void printDebugInfo() {
  Serial.println();
  Serial.println("[DEBUG] === System Info ===");
  Serial.print("[DEBUG] Free Heap: ");
  #ifdef ESP32
    Serial.print(ESP.getFreeHeap());
  #else
    Serial.print(ESP.getFreeHeap());
  #endif
  Serial.println(" bytes");
  
  Serial.print("[DEBUG] WiFi RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  
  Serial.print("[DEBUG] Uptime: ");
  Serial.print(millis() / 1000);
  Serial.println(" seconds");
  Serial.println("=======================");
}

/*
 * ========================================
 * CATATAN PENTING:
 * ========================================
 * 
 * 1. Untuk waktu yang akurat, tambahkan NTP client:
 *    #include <NTPClient.h>
 *    #include <WiFiUdp.h>
 * 
 * 2. Untuk production, gunakan autentikasi yang lebih aman:
 *    - Service Account JSON
 *    - OAuth2.0 tokens
 * 
 * 3. Optimasi untuk battery-powered devices:
 *    - Gunakan deep sleep mode
 *    - Wake up hanya saat akan mengirim data
 * 
 * 4. Handle Firebase quota limits:
 *    - Batasi frekuensi write operations
 *    - Gunakan batch writing jika memungkinkan
 * 
 * ========================================
 */
