/*
  第2章 基本パイプライン：BME280→WiFi→GAS→スプレッドシート
  ssid・password・gasUrlを書き換えてから書き込んでください。
  ボード選択：ESP32 Dev Module（または手持ちのESP32ボード）
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <BME280I2C.h>
#include <Wire.h>

const char* ssid     = "YOUR_WIFI_SSID";          // 【★変更要】WiFiのSSID
const char* password = "YOUR_WIFI_PASSWORD";       // 【★変更要】WiFiのパスワード
const char* gasUrl   = "YOUR_GAS_DEPLOYMENT_URL";  // 【★変更要】GASのデプロイURL

BME280I2C bme;

void setup() {
  Serial.begin(115200);

  Wire.begin();
  while (!bme.begin()) {
    Serial.println("BME280が見つかりません");
    delay(1000);
  }

  WiFi.begin(ssid, password);
  Serial.print("WiFi接続中");
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("接続失敗、再試行...");
    delay(500);
  }
  Serial.println("接続しました: " + WiFi.localIP().toString());
}

void loop() {
  float temp, humi, pres;
  BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
  BME280::PresUnit presUnit(BME280::PresUnit_hPa);
  bme.read(pres, temp, humi, tempUnit, presUnit);

  Serial.println("temp=" + String(temp) + ", humi=" + String(humi) + ", pres=" + String(pres));

  String json = "{\"temperature\":" + String(temp) +
                ",\"humidity\":"    + String(humi) +
                ",\"pressure\":"    + String(pres) + "}";

  HTTPClient http;
  http.begin(gasUrl);
  http.setTimeout(60000);
  http.addHeader("Content-Type", "application/json");
  int httpCode = http.POST(json);

  if (httpCode > 0 && httpCode < 500) {
    Serial.println("送信成功 (code: " + String(httpCode) + ")");
  } else {
    Serial.println("送信失敗 (code: " + String(httpCode) + ")");
  }

  http.end();

  delay(30 * 60 * 1000); // 30分待つ
}
