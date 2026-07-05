/*
ボタンがないときはconfig=trueにして設定
CPU=80MHz
Flash=80MHz
*/

//-----
#include <ESPmDNS.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <CircularBuffer.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include "ping/ping.h"
#include "esp_ping.h"

#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
//----- ping -----
#include "ESP32Ping.h"
//----- device -----
#include "Button.h"
#include "Buzzer.h"
#include "BME280Driver.h"
#include "Display.h"
//----- Config -----
#include "Setting.h"
Setting stg;
//----- WiFiMan -----
#include "WiFiMan.h"
WebServer server(80);
//----- Config -----
#include "Config.h"
Config cfg;
//----- JSON -----
#include "JsonHelper.h"
//----- Google App Script  -----
#include "GoogleAppScript.h"
GoogleAppScript gas;
//----- OTA -----
//#include "OTA.h"

bool isConfigMode = false;
time_t startTime;

void setup()
{
  Serial.begin(115200);
  stg.load();

  Buzzer.setup();
  Button.setup();
  BME280.setup();
  BME280temperature.setup(BME280I2C::I2CAddr_0x77); //SDO pin=HIGH
  Display.setup();
  time(&startTime);

  Buzzer.Pi();
  delay(1000*3);

  int pushing = 0;
  while( Button.IsPushing() )
  {
    Serial.println("pushing config button...");
    ++pushing;
    delay(100);
    if( pushing > 10*3 )  //3sec
    {
      isConfigMode = true;
      Buzzer.Error();
      break;
    }
  }

  if( isConfigMode )
  {
    Serial.println("Config mode");
    cfg.setup();
  }
  else
  {
    Serial.println("Normal mode");
  }
}


void loop()
{
  if( isConfigMode )
  {
    cfg.loop();
    delay(10);
    time_t now;
    time(&now);
    if( now > 60*5 )  //5min
    {
      //長期に設定を開いていた場合
    }
    float frieza = BME280.Temp2();  //フリーザさんせー温度、小数点１位まで
    float temp = BME280temperature.Temp2();  //気温センサー温度、小数点１位まで
    const int elapse = 3; //３秒間隔で表示切り替え
    if( (now / elapse) % 2 == 0 )
    {
      Display.temp(frieza);
    }
    else
    {
      Display.temp(temp);
    }
  }
  else
  {
    for( int i = 0; i < 983; i++ )  //時間調整
    {
      //OTA.loop();
      delay(1);
    }
    //delay(1000); //1sec loop
    static float oldFrieza = 0;
    float frieza = BME280.Temp2();  //小数点１位まで
    float temp = BME280temperature.Temp2();
    float pres = BME280temperature.Pres();
    if( oldFrieza != frieza )
    {
      Display.bright();
      oldFrieza = frieza;
    }
    if( frieza > 99.9 || frieza < -99.9)
    {
      Serial.println("frieza Sensor error!");
      //BME280.setup();
      ESP.restart();
    }

    static int gasCounter = 0;
    Display.now((gasCounter / 3) % 2 == 0 ? frieza : temp);
    Display.tick();

    static bool first = true;
    if( (gasCounter++) % (stg.interval*60) == 0 )
    {
      //WiFiMan::Off();
      //if( !WiFiMan::OnSTA(true) )
      if( !gas.setup() )
      {
        ESP.restart();
      }
      if( gas.Upload(stg.place, frieza, temp, pres, first) )
      {
        first = false;
        Buzzer.OK();
        WiFiMan::Off();  //省電力のため
      }
      else
      {
        Buzzer.ERR();
        ESP.restart();
      }
    }
  }
}
