/*
 * Lab 1: การเขียนโปรแกรม IoT เบื้องต้น
 * ======================================
 * อุปกรณ์ : ESP32, เซนเซอร์ DHT22, LED, Relay
 * Library  : DHT sensor library by Adafruit
 *
 * การต่อวงจร:
 *   DHT22  DATA  → GPIO 4
 *   DHT22  VCC   → 3.3V
 *   DHT22  GND   → GND
 *   LED    +     → GPIO 2 (ผ่านตัวต้านทาน 220Ω)
 *   Relay  IN    → GPIO 5
 *   Relay  VCC   → 5V
 *   Relay  GND   → GND
 */

#include "DHT.h"

// ──────────────────────────────────────
// กำหนด Pin และค่าคงที่
// ──────────────────────────────────────
#define DHT_PIN         4       // ขา DATA ของ DHT22
#define DHT_TYPE        DHT22
#define LED_PIN         2       // LED บนบอร์ด หรือ LED ภายนอก
#define RELAY_PIN       5       // ขา IN ของ Relay module
#define TEMP_THRESHOLD  30.0    // °C — เปิด LED/Relay เมื่อเกินค่านี้

DHT dht(DHT_PIN, DHT_TYPE);

// ──────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN,   OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(LED_PIN,   LOW);
  digitalWrite(RELAY_PIN, LOW);

  dht.begin();

  Serial.println("============================");
  Serial.println(" Lab 1: IoT Basics — ESP32  ");
  Serial.println("============================");
}

// ──────────────────────────────────────
void loop() {
  delay(2000);   // DHT22 ต้องรออย่างน้อย 2 วินาทีระหว่างการอ่าน

  float temperature = dht.readTemperature();   // หน่วย °C
  float humidity    = dht.readHumidity();      // หน่วย %

  // ตรวจสอบว่าอ่านค่าสำเร็จหรือไม่
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("[ERROR] อ่านค่า DHT22 ไม่ได้ — ตรวจสอบการต่อสาย");
    return;
  }

  // แสดงผลบน Serial Monitor
  Serial.printf("อุณหภูมิ : %5.1f °C   ความชื้น : %5.1f %%\n",
                temperature, humidity);

  // ──── Logic ควบคุม LED และ Relay ────
  if (temperature > TEMP_THRESHOLD) {
    digitalWrite(LED_PIN,   HIGH);
    digitalWrite(RELAY_PIN, HIGH);
    Serial.printf("[ALERT] อุณหภูมิสูงเกิน %.1f°C → LED/Relay เปิด\n",
                  TEMP_THRESHOLD);
  } else {
    digitalWrite(LED_PIN,   LOW);
    digitalWrite(RELAY_PIN, LOW);
    Serial.println("[OK]    อุณหภูมิปกติ → LED/Relay ปิด");
  }
}
