/*
 * Lab 6: โครงงาน IoT — Template เริ่มต้น
 * ==========================================
 * Library  : PubSubClient, ArduinoJson, DHT sensor library
 *
 * คำแนะนำการใช้ Template นี้:
 *   1. แก้ไขส่วน "ตั้งค่าโครงงาน" ด้านล่าง
 *   2. เพิ่ม/เปลี่ยน Pin ตามเซนเซอร์ที่กลุ่มเลือกใช้
 *   3. แก้ไข publishSensorData() ให้ส่งข้อมูลจากเซนเซอร์จริง
 *   4. แก้ไข onCommand() ให้รับคำสั่งตามที่ต้องการ
 *
 * โครงสร้าง MQTT Topics:
 *   {PROJECT}/{LOCATION}/data     ← ESP32 ส่งข้อมูลเซนเซอร์ (JSON)
 *   {PROJECT}/{LOCATION}/status   ← สถานะการเชื่อมต่อ (online/offline)
 *   {PROJECT}/{LOCATION}/command  ← App/Dashboard ส่งคำสั่งมา
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "DHT.h"

// ══════════════════════════════════════
//  ตั้งค่าโครงงาน (แก้ไขส่วนนี้)
// ══════════════════════════════════════
#define PROJECT_NAME   "SmartFarm"      // ชื่อโครงงานของกลุ่ม (ไม่มีช่องว่าง)
#define LOCATION       "greenhouse1"    // ชื่อสถานที่/ห้อง

const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_SERVER   = "192.168.1.100";
const int   MQTT_PORT     = 1883;

// ══════════════════════════════════════
//  Pin ของเซนเซอร์และแอคชูเอเตอร์
//  (แก้ไขตามวงจรของกลุ่ม)
// ══════════════════════════════════════
#define DHT_PIN     4    // DHT22 - อุณหภูมิ/ความชื้น
#define DHT_TYPE    DHT22
#define LED_PIN     2    // LED แจ้งเตือน
#define RELAY_PIN   5    // Relay ควบคุมอุปกรณ์
// เพิ่ม pin อื่นที่กลุ่มใช้:
// #define SOIL_PIN  34   // เซนเซอร์ความชื้นดิน (Analog)
// #define PIR_PIN   13   // เซนเซอร์ตรวจจับการเคลื่อนไหว
// #define TRIG_PIN  12   // Ultrasonic TRIG
// #define ECHO_PIN  14   // Ultrasonic ECHO

// ══════════════════════════════════════
//  MQTT Topics (ไม่ต้องแก้ถ้าตั้ง PROJECT_NAME แล้ว)
// ══════════════════════════════════════
const String BASE    = String(PROJECT_NAME) + "/" + LOCATION;
const String T_DATA  = BASE + "/data";
const String T_STAT  = BASE + "/status";
const String T_CMD   = BASE + "/command";

const unsigned long PUBLISH_INTERVAL = 5000;   // ส่งข้อมูลทุก 5 วินาที

// ──────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient   espClient;
PubSubClient client(espClient);
unsigned long lastPublish = 0;

// ══════════════════════════════════════
//  รับคำสั่งจาก App หรือ Dashboard
//  รูปแบบ JSON: {"device":"relay","state":"ON"}
// ══════════════════════════════════════
void onCommand(char* topic, byte* payload, unsigned int length) {
  String raw = "";
  for (unsigned int i = 0; i < length; i++) raw += (char)payload[i];
  Serial.println("[CMD] " + raw);

  StaticJsonDocument<128> doc;
  if (deserializeJson(doc, raw) != DeserializationError::Ok) {
    Serial.println("[CMD] JSON ผิดรูปแบบ");
    return;
  }

  String device = doc["device"] | "";
  String state  = doc["state"]  | "";
  bool   on     = (state == "ON");

  if      (device == "led")   digitalWrite(LED_PIN,   on ? HIGH : LOW);
  else if (device == "relay") digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  // เพิ่ม device อื่นๆ ที่นี่

  Serial.printf("[CMD] %s → %s\n", device.c_str(), state.c_str());
}

// ══════════════════════════════════════
//  ส่งข้อมูลเซนเซอร์ขึ้น MQTT (JSON)
//  แก้ไขฟังก์ชันนี้ตามเซนเซอร์ของกลุ่ม
// ══════════════════════════════════════
void publishSensorData() {
  StaticJsonDocument<256> doc;

  // ── เซนเซอร์พื้นฐาน (DHT22) ──
  float temp = dht.readTemperature();
  float humi = dht.readHumidity();
  if (!isnan(temp)) doc["temperature"] = serialized(String(temp, 1));
  if (!isnan(humi)) doc["humidity"]    = serialized(String(humi, 1));

  // ── เพิ่มเซนเซอร์อื่นตามโครงงาน ──
  // int soil = map(analogRead(SOIL_PIN), 4095, 0, 0, 100);
  // doc["soil_moisture"] = soil;
  // doc["motion"] = digitalRead(PIR_PIN) == HIGH;

  doc["uptime_s"] = millis() / 1000;

  String payload;
  serializeJson(doc, payload);

  bool ok = client.publish(T_DATA.c_str(), payload.c_str());
  Serial.println(ok ? "[→ MQTT] " + payload : "[✗ MQTT] Publish ล้มเหลว");
}

// ──────────────────────────────────────
void connectWiFi() {
  Serial.print("WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println(" OK — " + WiFi.localIP().toString());
}

void connectMQTT() {
  String clientId = String(PROJECT_NAME) + "_ESP32";
  while (!client.connected()) {
    Serial.print("MQTT...");
    if (client.connect(clientId.c_str(), NULL, NULL,
                       T_STAT.c_str(), 0, true, "offline")) {
      // Will message: ถ้า ESP32 หลุดการเชื่อมต่อ Broker จะส่ง "offline" ให้เอง
      client.subscribe(T_CMD.c_str());
      client.publish(T_STAT.c_str(), "online", true);
      Serial.println(" OK — Subscribe: " + T_CMD);
    } else {
      Serial.printf(" ล้มเหลว (%d)\n", client.state()); delay(5000);
    }
  }
}

// ──────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN,   OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  dht.begin();

  Serial.println("===========================");
  Serial.println(" " + String(PROJECT_NAME) + " — " + LOCATION);
  Serial.println("===========================");

  connectWiFi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(onCommand);
  connectMQTT();

  Serial.println("ระบบพร้อมทำงาน");
  Serial.println("Topic ข้อมูล  : " + T_DATA);
  Serial.println("Topic ควบคุม  : " + T_CMD);
}

// ──────────────────────────────────────
void loop() {
  if (!client.connected()) connectMQTT();
  client.loop();

  if (millis() - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = millis();
    publishSensorData();
  }

  // ══ เพิ่ม Logic ของโครงงานที่นี่ ══
  // ตัวอย่าง: เปิด Relay อัตโนมัติเมื่ออุณหภูมิสูง
  // float t = dht.readTemperature();
  // if (!isnan(t)) digitalWrite(RELAY_PIN, t > 35 ? HIGH : LOW);
}
