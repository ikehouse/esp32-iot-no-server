#include <Arduino.h>
#include <ESP32Servo.h>


#define KWH_DEG1  5
#define KWH_DEG2  19
Servo kwh_Servo;  // create servo object to control a servo

#define RESET_DEG1  29
#define RESET_DEG2  12
Servo reset_Servo;  // create servo object to control a servo


void setupServo() {
  kwh_Servo.attach(2); // サーボを指定したピンに接続
  reset_Servo.attach(12); // サーボを指定したピンに接続
}

void loopServo() {
  kwh_Servo.write(KWH_DEG1); // 0度の位置に移動
  delay(300); // 1秒待つ
  kwh_Servo.write(KWH_DEG2); // 90度の位置に移動
  delay(1000); // 1秒待つ

  reset_Servo.write(RESET_DEG1); // 0度の位置に移動
  delay(3000); // 1秒待つ
  reset_Servo.write(RESET_DEG2); // 90度の位置に移動
  delay(1000); // 1秒待つ
}
