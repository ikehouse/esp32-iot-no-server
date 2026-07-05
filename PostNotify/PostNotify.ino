//-----
#include <ESPmDNS.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <CircularBuffer.hpp>
#include <ArduinoOTA.h>
#include <Preferences.h>

#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
//----- ping -----
#include "ESP32Ping.h"

#include "Power.h"
#include "Button.h"
#include "Buzzer.h"
//----- Config -----
#include "Setting.h"
Setting stg;
//----- WiFiMan -----
#include "WiFiMan.h"
WebServer server(80);
#include "Config.h"
Config cfg;
#include "GoogleAppScript.h"
GoogleAppScript gas;

bool isConfigMode = false;
time_t startTime;

void setup()
{
  Power.setup();
  Power.ON();
  Buzzer.setup();
  Buzzer.Pi();
  Button.setup();
  Serial.begin(115200);
  time(&startTime);

  int pushing = 0;
  while( Button.IsPushing() )
  {
    Serial.println("pushing config button...");
    ++pushing;
    delay(100);
    if( pushing > 10*5 )  //5秒以上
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
    stg.LoadSave(false);
  }
}


void loop()
{
  if( isConfigMode )
  {
    cfg.loop();
    time_t now;
    time(&now);
    if( now > 60*5 )  //5min
    {
      Buzzer.Error();
      Power.OFF();
    }
  }
  else
  {
    if( !gas.setup() || !gas.Upload(stg.place) )
    {
      Buzzer.ERR();
    }
    else
    {
      Buzzer.OK();
    }
    Power.OFF();
    delay(1000*60*60*24);
  }
}
