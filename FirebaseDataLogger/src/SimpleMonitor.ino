/*
 * Contoh Alternatif: Data Logger Sederhana (Tanpa Sensor Eksternal)
 * 
 * Versi ini menggunakan data internal ESP (suhu CPU, RSSI, dll)
 * Cocok untuk testing tanpa sensor eksternal
 */

// ==================== KONFIGURASI ====================

#define WIFI_SSID "NAMA_WIFI_ANDA"
#define WIFI_PASSWORD "PASSWORD_WIFI_ANDA"

#define FIREBASE_HOST "https://YOUR_PROJECT_ID.firebaseio.com"
#define FIREBASE_API_KEY "YOUR_API_KEY"

#define DATABASE_PATH "/device_monitor"
#define DATA_INTERVAL 15000  // 15 detik

// ==================== LIBRARY INCLUDES ====================

#include <WiFi.h>
// #include <ESP8266WiFi.h>  // Uncomment untuk ESP8266

#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ==================== GLOBAL VARIABLES ====================

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long lastSendTime = 0;

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println();
  Serial.println("========================================");
  Serial.println("  Firebase Device Monitor");
  Serial.println("========================================");
  
  // Connect to WiFi
  Serial.print("[INFO] Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[SUCCESS] Connected!");
    Serial.print("[INFO] IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[ERROR] Connection failed!");
    return;
  }
  
  // Setup Firebase
  config.host = FIREBASE_HOST;
  config.api_key = FIREBASE_API_KEY;
  config.token_status_callback = tokenStatusCallback;
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("[INFO] Ready to monitor!");
  Serial.println();
}

// ==================== MAIN LOOP ====================

void loop() {
  if (millis() - lastSendTime >= DATA_INTERVAL) {
    lastSendTime = millis();
    
    // Collect device data
    int rssi = WiFi.RSSI();
    unsigned long freeHeap = ESP.getFreeHeap();
    unsigned long uptime = millis() / 1000;
    
    #ifdef ESP32
      float temp = temperatureRead();
    #else
      float temp = -999.0;  // ESP8266 doesn't have internal temp sensor
    #endif
    
    Serial.println("----------------------------------------");
    Serial.print("[INFO] RSSI: ");
    Serial.println(rssi);
    Serial.print("[INFO] Free Heap: ");
    Serial.println(freeHeap);
    Serial.print("[INFO] Uptime: ");
    Serial.println(uptime);
    #ifdef ESP32
      Serial.print("[INFO] CPU Temp: ");
      Serial.println(temp);
    #endif
    
    // Send to Firebase
    String path = String(DATABASE_PATH) + "/device_" + WiFi.macAddress();
    String jsonData = "{";
    jsonData += "\"rssi\":" + String(rssi) + ",";
    jsonData += "\"free_heap\":" + String(freeHeap) + ",";
    jsonData += "\"uptime\":" + String(uptime) + ",";
    jsonData += "\"ip_address\":\"" + WiFi.localIP().toString() + "\",";
    jsonData += "\"mac_address\":\"" + WiFi.macAddress() + "\",";
    jsonData += "\"timestamp\":" + String(millis());
    #ifdef ESP32
      jsonData += ",\"cpu_temperature\":" + String(temp, 2);
    #endif
    jsonData += "}";
    
    Serial.print("[INFO] Sending to Firebase... ");
    
    if (Firebase.RTDB.setString(&fbdo, path, jsonData)) {
      Serial.println("SUCCESS!");
    } else {
      Serial.println("FAILED!");
      Serial.print("[ERROR] ");
      Serial.println(fbdo.errorReason());
    }
    
    Serial.println();
  }
  
  delay(100);
}
