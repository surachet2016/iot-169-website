/*
 * Lab 2: โปรโตคอล MQTT สำหรับ IoT
 * ==================================
 * อุปกรณ์ : ESP32, เซนเซอร์ DHT22
 * Library  : PubSubClient by Nick O'Leary, DHT sensor library by Adafruit
 *
 * ขั้นตอนเตรียม Mosquitto Broker (บน PC):
 *   Windows : ดาวน์โหลด https://mosquitto.org/download/
 *             รัน: mosquitto -v
 *   macOS   : brew install mosquitto
 *             brew services start mosquitto
 *   Linux   : sudo apt install mosquitto mosquitto-clients
 *             sudo systemctl start mosquitto
 *
 * ทดสอบด้วย MQTT Explorer:
 *   1. เปิด MQTT Explorer เชื่อมต่อ Host: localhost หรือ IP ของ PC
 *   2. Subscribe: lab/room1/#
 *   3. เปิด Serial Monitor ของ ESP32 — ดูค่าที่ส่งออก
 *   4. Publish topic: lab/room1/led  message: ON หรือ OFF
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

// ──────────────────────────────────────
// *** ตั้งค่าตามเครือข่ายของคุณ ***
// ──────────────────────────────────────
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_SERVER   = "192.168.1.100";  // IP เครื่อง Broker (ดูด้วย ipconfig/ifconfig)
const int   MQTT_PORT     = 1883;
const char* CLIENT_ID     = "ESP32_Lab2";

// MQTT Topics
const char* TOPIC_TEMP  = "lab/room1/temperature";
const char* TOPIC_HUMI  = "lab/room1/humidity";
const char* TOPIC_LED   = "lab/room1/led";      // subscribe รับคำสั่ง

// Pins
#define DHT_PIN   4
#define DHT_TYPE  DHT22
#define LED_PIN   2

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient   espClient;
PubSubClient client(espClient);

// ──────────────────────────────────────
// Callback: รับข้อความจาก Broker
// ──────────────────────────────────────
void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.printf("[MQTT ←] Topic: %-30s  Msg: %s\n", topic, msg.c_str());

  if (String(topic) == TOPIC_LED) {
    if      (msg == "ON")  { digitalWrite(LED_PIN, HIGH); Serial.println("         LED เปิด"); }
    else if (msg == "OFF") { digitalWrite(LED_PIN, LOW);  Serial.println("         LED ปิด");  }
  }
}

// ──────────────────────────────────────
void connectWiFi() {
  Serial.print("กำลังเชื่อมต่อ WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK — IP: " + WiFi.localIP().toString());
}

void connectMQTT() {
  while (!client.connected()) {
    Serial.print("กำลังเชื่อมต่อ MQTT...");
    if (client.connect(CLIENT_ID)) {
      Serial.println("สำเร็จ");
      client.subscribe(TOPIC_LED);
      Serial.printf("Subscribe: %s\n", TOPIC_LED);
    } else {
      Serial.printf("ล้มเหลว (rc=%d) รอ 5 วินาที\n", client.state());
      delay(5000);
    }
  }
}

// ──────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  Serial.println("============================");
  Serial.println(" Lab 2: MQTT Protocol       ");
  Serial.println("============================");

  connectWiFi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(onMessage);
  connectMQTT();
}

// ──────────────────────────────────────
void loop() {
  if (!client.connected()) connectMQTT();
  client.loop();   // ต้องเรียกเพื่อรับ message ที่เข้ามา

  float temp = dht.readTemperature();
  float humi = dht.readHumidity();

  if (!isnan(temp) && !isnan(humi)) {
    // retain = true → Broker เก็บค่าล่าสุดไว้ให้ subscriber ที่เพิ่งเชื่อมต่อ
    client.publish(TOPIC_TEMP, String(temp, 1).c_str(), true);
    client.publish(TOPIC_HUMI, String(humi, 1).c_str(), true);
    Serial.printf("[MQTT →] Temp: %.1f°C  Humidity: %.1f%%\n", temp, humi);
  } else {
    Serial.println("[ERROR] อ่านค่า DHT22 ไม่ได้");
  }

  delay(5000);   // Publish ทุก 5 วินาที
}
