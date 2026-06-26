/*
 * Lab 5: ความมั่นคงปลอดภัย IoT — MQTT over TLS
 * ================================================
 * อุปกรณ์ : ESP32, DHT22
 * Library  : PubSubClient, DHT sensor library
 *
 * ขั้นตอนสร้าง Certificate ด้วย OpenSSL (รันบน terminal):
 *
 *   # 1. สร้าง CA (Certificate Authority)
 *   openssl genrsa -out ca.key 2048
 *   openssl req -new -x509 -days 1826 -key ca.key -out ca.crt \
 *     -subj "/CN=IoT-Lab-CA"
 *
 *   # 2. สร้าง Server Certificate สำหรับ Mosquitto
 *   openssl genrsa -out server.key 2048
 *   openssl req -new -key server.key -out server.csr \
 *     -subj "/CN=192.168.1.100"     ← ใส่ IP ของเครื่อง Broker
 *   openssl x509 -req -days 1826 -in server.csr \
 *     -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt
 *
 * mosquitto.conf (เพิ่มบรรทัดเหล่านี้):
 *   listener 8883
 *   cafile   /path/to/ca.crt
 *   certfile /path/to/server.crt
 *   keyfile  /path/to/server.key
 *   require_certificate false
 *
 * เพิ่ม Username/Password (password_file):
 *   mosquitto_passwd -c /etc/mosquitto/passwd iotuser
 *   (กรอก password ที่ต้องการ)
 *   เพิ่มใน mosquitto.conf:
 *   password_file /etc/mosquitto/passwd
 *   allow_anonymous false
 *
 * วิธีคัดลอก ca.crt ลงโค้ด:
 *   cat ca.crt   แล้ว copy ทั้งหมดรวมบรรทัด BEGIN/END ลงใน CA_CERT ด้านล่าง
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"

// ──────────────────────────────────────
// *** ตั้งค่า ***
// ──────────────────────────────────────
const char* WIFI_SSID    = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD= "YOUR_WIFI_PASSWORD";

const char* MQTT_SERVER  = "192.168.1.100";  // IP เครื่อง Broker
const int   MQTT_TLS_PORT= 8883;             // Port TLS (ไม่ใช่ 1883)
const char* MQTT_USER    = "iotuser";
const char* MQTT_PASS    = "iotpassword";
const char* CLIENT_ID    = "ESP32_Secure";

// Topics (ใช้ secure/ เพื่อแยกจาก Lab ก่อนหน้า)
const char* TOPIC_TEMP   = "secure/room1/temperature";
const char* TOPIC_HUMI   = "secure/room1/humidity";

// Pins
#define DHT_PIN  4
#define DHT_TYPE DHT22
#define LED_PIN  2

// ──────────────────────────────────────
// CA Certificate — วางเนื้อหา ca.crt ที่นี่
// ──────────────────────────────────────
const char* CA_CERT = R"(
-----BEGIN CERTIFICATE-----
วางเนื้อหาของ ca.crt ตรงนี้
(ดูขั้นตอนด้านบนเพื่อสร้าง Certificate)
-----END CERTIFICATE-----
)";

// ──────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);
WiFiClientSecure secureClient;
PubSubClient     client(secureClient);

void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.printf("[MQTT ← TLS] %s : %s\n", topic, msg.c_str());
}

void connectWiFi() {
  Serial.print("กำลังเชื่อมต่อ WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nIP: " + WiFi.localIP().toString());
}

void connectMQTT() {
  secureClient.setCACert(CA_CERT);   // ตั้งค่า CA Certificate

  while (!client.connected()) {
    Serial.print("กำลังเชื่อมต่อ MQTT TLS (port 8883)...");
    // ใช้ Username/Password ด้วย
    if (client.connect(CLIENT_ID, MQTT_USER, MQTT_PASS)) {
      Serial.println("เชื่อมต่อ TLS สำเร็จ ✓");
      Serial.println("ข้อมูลถูกเข้ารหัสด้วย TLS/SSL แล้ว");
    } else {
      Serial.printf("ล้มเหลว rc=%d — ตรวจสอบ Certificate และ IP\n", client.state());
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

  Serial.println("================================");
  Serial.println(" Lab 5: MQTT over TLS/SSL       ");
  Serial.println("================================");

  connectWiFi();
  client.setServer(MQTT_SERVER, MQTT_TLS_PORT);
  client.setCallback(onMessage);
  connectMQTT();
}

// ──────────────────────────────────────
void loop() {
  if (!client.connected()) connectMQTT();
  client.loop();

  float temp = dht.readTemperature();
  float humi = dht.readHumidity();

  if (!isnan(temp) && !isnan(humi)) {
    client.publish(TOPIC_TEMP, String(temp, 1).c_str(), true);
    client.publish(TOPIC_HUMI, String(humi, 1).c_str(), true);
    Serial.printf("[MQTT → TLS] Temp: %.1f°C  Humi: %.1f%%  (ข้อมูลถูกเข้ารหัส)\n",
                  temp, humi);
  }

  delay(5000);
}
