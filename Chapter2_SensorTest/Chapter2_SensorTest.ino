/*
  第2章 BME280センサー動作確認スケッチ
  WiFi不要。シリアルモニタ（115200bps）で動作確認できます。
  ボード選択：ESP32 Dev Module（または手持ちのESP32ボード）
*/

#include <BME280I2C.h>
#include <Wire.h>

BME280I2C bme;

void setup() {
  Serial.begin(115200);
  Wire.begin();

  while (!bme.begin()) {
    Serial.println("BME280が見つかりません。配線を確認してください。");
    delay(1000);
  }

  switch (bme.chipModel()) {
    case BME280::ChipModel_BME280:
      Serial.println("BME280を検出しました（温度・湿度・気圧）");
      break;
    case BME280::ChipModel_BMP280:
      Serial.println("BMP280を検出しました（温度・気圧のみ）");
      break;
    default:
      Serial.println("不明なセンサーです");
  }
}

void loop() {
  float temp, humi, pres;
  BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
  BME280::PresUnit presUnit(BME280::PresUnit_hPa);
  bme.read(pres, temp, humi, tempUnit, presUnit);

  Serial.println("温度: " + String(temp) + " ℃");
  Serial.println("湿度: " + String(humi) + " %");
  Serial.println("気圧: " + String(pres) + " hPa");
  Serial.println("---");

  delay(5000);
}
