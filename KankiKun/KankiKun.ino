/*
ブザー pin17
リセット pin0 ESP32に付いているボタン
ESPの種類は、ESP32 PICO-D4を選択
BME280は3.3V駆動、I2C駆動
SCL-pin22
SDA-pin21

MH-Z19Eは2つ目のハードウェアシリアルを使う
pin16:RX2
pin17:TX2
*/
//#define DEBUG_MHZ19C
//#define DEBUG_DIGIT4

#include <Arduino.h>

//--- Config mode button -----
#define RESET_PIN 0

//----- WiFi -----
#include <WiFiMulti.h>
#include <HTTPClient.h>

//----- Buzzer -----
#include "Buzzer.h"
Buzzer buzzer;

//----- Config -----
#include "Config.h"
WiFiServer __server(80);
Config cfg(__server);

//----- BME280 -----
#include "BME280Driver.h"
BME280Driver bme;

//----- MH-Z19C -----
#include "MHZ19C.h"
HMZ19C co2sensor;

//----- GoogleAppScript -----
#include "GoogleAppScript.h"
GoogleAppScript gas;

//----- TM1637 -----
#include "Digit4.h"
Digit4 digit4;

bool ReadResetBtn()
{
  return digitalRead(RESET_PIN) == LOW;
}

RTC_DATA_ATTR bool deepSleep = false;
RTC_DATA_ATTR int deepSleepCnt = 0;
bool configMode = false;

void setup()
{
  Serial.begin(115200);

  buzzer.setup();
  digit4.setup();

  pinMode(RESET_PIN, INPUT_PULLUP);

  if (!deepSleep)
  {
    for (int t = 10; t > 0; t--)
    {
      if (ReadResetBtn())
      {
        configMode = true;
        buzzer.ERR();
        break;
      }
      String msg = "Wait " + String(t) + "...";
      Serial.println(msg);
      buzzer.SHORT();
      digit4.showCO2(t);
      delay(1000);
    }
  }

  if (configMode)
  {
    Serial.println("Config mode");
    cfg.setup();
  }
  else
  {
    Serial.println("Normal mode");
    bme.setup();
    co2sensor.setup();
    cfg.LoadSave(false);
    gas.setup();
  }
}

void loop()
{
#ifdef DEBUG_MHZ19C
  loopDebugMHZ19E();
#endif
#ifdef DEBUG_DIGIT4
  loopDigit4();
#endif
#if true
  loopNormal();
#endif
}

void loopDigit4()
{
  static float co2 = 990, temp = -10, humi = 10, press = 100;
  co2 += 1;
  temp += 0.1;
  humi += 0.1;
  press += 1;
  digit4.value(co2, temp, humi, press);
  digit4.tick();
  delay(1000*1);
}

void loopDebugMHZ19E()
{
    int co2 = 0;
    int temp = 0;
    co2sensor.Read(co2, temp);
    Serial.println(String(co2)+"ppm, temp="+temp);
    delay(1000*10);
}

void loopNormal()
{
  if (configMode)
  {
    cfg.loop();
  }
  else
  {
#define CO2LOOP 3*60 //3分に1回、CO2判定
    static int co2loop = CO2LOOP;
    static int configLoop = cfg.measureInter*60;
    
    digit4.tick();

    //1分に1回
    float temp, humi = 0, pres = 0;
    if( !bme.NoSensor() )
    {
      bme.Read(temp, humi, pres);
    }
    int co2 = 0;
    int temp2 = 0;
    co2sensor.Read(co2, temp2);
    if( bme.NoSensor() )
    {
      temp = temp2;
    }
    Serial.println(String("temp=") + temp + ", humi=" + humi + ", pres=" + pres + ", CO2=" + co2);
    digit4.value( co2, temp, humi, pres );

    bool upload = false;

    //CO2濃度警報
    if( --co2loop <= 0 )
    {
      co2loop = CO2LOOP;
      if( co2 >= cfg.co2level1 )
      {
        upload = true;
        buzzer.LONG();
      }
      else if( co2 >= cfg.co2level2 )
      {
        upload = true;
        buzzer.ERR();
      }
    }

    //Config分に1回通知
    if( --configLoop <= 0 )
    {
      upload = true;
      configLoop = cfg.measureInter*60;
    }

    if( upload )
    {
      gas.Upload(cfg.place, pres, temp, humi, co2);
    }

    delay( 1000 ); //1秒まち
  }
}
