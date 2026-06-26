/*
 * Lab 4: Cloud IoT & Data Pipeline
 * ==================================
 * อุปกรณ์ : ESP32, DHT22
 * Library  : Firebase ESP Client (mobizt), DHT sensor library, ArduinoJson
 *
 * ขั้นตอนเตรียม Firebase:
 *   1. ไปที่ https://console.firebase.google.com → สร้าง Project ใหม่
 *   2. เปิด Realtime Database → สร้าง Database → เลือก Test mode
 *   3. คัดลอก Database URL (เช่น your-project-rtdb.firebaseio.com)
 *   4. Project Settings → Web API Key
 *   5. Authentication → Sign-in method → เปิด Email/Password → เพิ่ม user
 *
 * ขั้นตอนรับ LINE Notify Token:
 *   1. ไปที่ https://notify-bot.line.me/th/
 *   2. เข้าสู่ระบบ → My page → Generate token
 *   3. เลือก Chat หรือ Group ที่ต้องการแจ้งเตือน → คัดลอก Token
 */

#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "DHT.h"
#include <HTTPClient.h>

// ──────────────────────────────────────
// *** ตั้งค่าก่อนใช้งาน ***
// ──────────────────────────────────────
const char* WIFI_SSID      = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD  = "YOUR_WIFI_PASSWORD";

#define FIREBASE_HOST      "your-project-default-rtdb.firebaseio.com"
#define FIREBASE_API_KEY   "YOUR_WEB_API_KEY"
#define USER_EMAIL         "student@email.com"
#define USER_PASSWORD      "yourpassword"

#define LINE_TOKEN         "YOUR_LINE_NOTIFY_TOKEN"
#define TEMP_ALERT_HIGH    33.0f   // °C แจ้งเตือนเมื่อเกินค่านี้
#define TEMP_ALERT_LOW     18.0f   // °C แจ้งเตือนเมื่อต่ำกว่าค่านี้

// Pins
#define DHT_PIN   4
#define DHT_TYPE  DHT22

// ──────────────────────────────────────
DHT          dht(DHT_PIN, DHT_TYPE);
FirebaseData fbData;
FirebaseAuth fbAuth;
FirebaseConfig fbConfig;

const unsigned long SEND_INTERVAL = 10000;   // ส่งทุก 10 วินาที
unsigned long lastSend     = 0;
bool          alertSent    = false;          // ป้องกันส่ง LINE ซ้ำ

// ──────────────────────────────────────
void sendLineNotify(String message) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin("https://notify-api.line.me/api/notify");
  http.addHeader("Authorization", "Bearer " + String(LINE_TOKEN));
  http.addHeader("Content-Type",  "application/x-www-form-urlencoded");
  int code = http.POST("message=" + message);
  Serial.printf("[LINE] HTTP %d\n", code);
  http.end();
}

void connectWiFi() {
  Serial.print("กำลังเชื่อมต่อ WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nIP: " + WiFi.localIP().toString());
}

// ──────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  dht.begin();
  connectWiFi();

  // ตั้งค่า Firebase
  fbConfig.host                        = FIREBASE_HOST;
  fbConfig.api_key                     = FIREBASE_API_KEY;
  fbAuth.user.email                    = USER_EMAIL;
  fbAuth.user.password                 = USER_PASSWORD;
  fbConfig.token_status_callback       = tokenStatusCallback;

  Firebase.begin(&fbConfig, &fbAuth);
  Firebase.reconnectWiFi(true);

  Serial.println("============================");
  Serial.println(" Lab 4: Cloud IoT Pipeline  ");
  Serial.println("============================");
}

// ──────────────────────────────────────
void loop() {
  if (!Firebase.ready()) return;
  if (millis() - lastSend < SEND_INTERVAL) return;
  lastSend = millis();

  float temp = dht.readTemperature();
  float humi = dht.readHumidity();

  if (isnan(temp) || isnan(humi)) {
    Serial.println("[ERROR] อ่านค่าเซนเซอร์ไม่ได้");
    return;
  }

  // ── ส่งข้อมูลขึ้น Firebase Realtime Database ──
  String base = "/sensor/room1/";
  bool ok = true;
  ok &= Firebase.RTDB.setFloat(&fbData, base + "temperature", temp);
  ok &= Firebase.RTDB.setFloat(&fbData, base + "humidity",    humi);
  ok &= Firebase.RTDB.setInt  (&fbData, base + "timestamp",   (int)(millis() / 1000));

  if (ok) {
    Serial.printf("[Firebase ✓] Temp: %.1f°C  Humidity: %.1f%%\n", temp, humi);
  } else {
    Serial.println("[Firebase ✗] " + fbData.errorReason());
  }

  // ── ส่งแจ้งเตือน LINE ──
  if (temp > TEMP_ALERT_HIGH && !alertSent) {
    String msg = "%0A%0A🌡 แจ้งเตือนอุณหภูมิสูง!%0A"
                 "อุณหภูมิ: " + String(temp, 1) + " °C%0A"
                 "ความชื้น: " + String(humi, 1) + " %%";
    sendLineNotify(msg);
    alertSent = true;
  } else if (temp <= TEMP_ALERT_HIGH) {
    alertSent = false;   // รีเซ็ตเมื่ออุณหภูมิกลับสู่ปกติ
  }
}
