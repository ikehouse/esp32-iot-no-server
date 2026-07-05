//----- WiFi -----
#include <WiFiMulti.h>
#include <HTTPClient.h>

#include <ESPmDNS.h>
#include <WiFi.h>
#include <Preferences.h>
#include <ArduinoOTA.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "ESP32Ping.h"

#include "JsonHelper.h"
#include "Buzzer.h"
#include "Encrypt.h"
#include "Setting.h"
#include "WiFiMan.h"
WebServer server(80);
#include "Config.h"
#include "GoogleAppScript.h"
#include "Rader.h"
#include "Button.h"
#include "LED.h"
#include "FirmUpdater.h"

void setup() 
{
  Serial.begin(115200);
  Rader.setup();
  Buzzer.setup();
  Button.setup();
  LED.setup();
  LED.Flash();
  Setting.LoadSave(false);

	for (uint8_t t = 10; t > 0; t--)
	{
		if (Button.IsPushed())
		{
			operationMode = config;
			Buzzer.ERR();
			break;
		}
		String msg;
		msg = "Wait " + String(t) + "...";
		Serial.println(msg);
		Buzzer.SHORT();
		delay(1000);
	}

  if( operationMode == config )
  {
    Config.setup();
  }
  else
  {
    GoogleAppScript.setup();
    String dummy;
    GoogleAppScript.Upload( Setting.GetSerialNo(), 0, Setting.ssKey, "poweron", dummy );

    /*
    String newfirm;
    GoogleAppScript.GetParam( "newfirm", newfirm );
    int sepIndex = newfirm.indexOf(";");
    String firmVer = newfirm.substring(0,sepIndex);
    firmVer.trim();
    String firmUrl = newfirm.substring(sepIndex+1);
    firmUrl.trim();
    Serial.printf( "FirmVer: %s\n", firmVer.c_str() );
    Serial.printf( "FirmUrl: %s\n", firmUrl.c_str() );
    if( firmVer != "" &&  strcmp( firmVer.c_str(), FIRMWARE_VERSION ) != 0 )
    {
      if( firmUrl != "")
      {
        Serial.println("Download firmware");
        FirmUpdater.setup();
        if( FirmUpdater.UpdateFromUrl(firmUrl) )
        {
          ESP.restart();
        }
      }
    }
    */
  }
}

void loop() 
{
  if( operationMode == config )
  {
    Config.loop();
  }
  else
  {
    static int reportCnt = 0;       //指定分でレポートするか
    static int forceReportCnt = 0;  //強制的にレポートするか

    delay(100);
    if( ++reportCnt >= 10*60*Setting.timespan )
    {
      reportCnt = 0;
      String rec;
      double activity = Rader.read(rec);
      String cmp = Rader.compressRec(rec);
      if( ++forceReportCnt >= 10 || activity > 0.0 )  //動きがあればレポートするが、ない場合は10回動きがなくても強制レポート
      {
        forceReportCnt = 0;
        GoogleAppScript.Upload( Setting.GetSerialNo(), activity, Setting.ssKey, Setting.monitorMode ? "report" : "standby", cmp );
      }
    }

    if( Button.IsPushed() )
    {
      reportCnt = 0;
      Rader.clear();
      Setting.monitorMode = !Setting.monitorMode;
      Setting.SaveMonitorMode();
      String status;
      if( Setting.monitorMode )
      {
        status = "start";
        Buzzer.OK();
      }
      else
      {
        status = "stop";
        Buzzer.ERR();
      }
      String dummy;
      GoogleAppScript.Upload( Setting.GetSerialNo(), 0, Setting.ssKey, status, dummy );
    }

    if( Rader.current() )
    {
      LED.Hit();
    }
    else
    {
      if( Setting.monitorMode )
      {
        LED.Flash();
      }
      else
      {
        LED.ON();
      }
    }
  }
}
