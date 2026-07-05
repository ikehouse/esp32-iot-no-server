RTC_DATA_ATTR enum OperationMode {
	run,
	config
} operationMode = run;

RTC_DATA_ATTR int serialNo = 0;
RTC_DATA_ATTR bool serialOutput = false;
RTC_DATA_ATTR char g_mdnsName[32];

#define PREF_FILENAME "HumanRader.cnf"
#define FIRMWARE_VERSION "001.000.000"

class _Setting
{
public:
	String ssid, password;
	String ssKey, googleHomeDevName;
	bool enableIPv6;
	int timespan;	//分単位のレポート間隔

	bool monitorMode;

public:
	_Setting()
	{
	}
	void SaveMonitorMode()
	{
		Preferences pref;

		Serial.println("--- preferences ---");

		if (!pref.begin(PREF_FILENAME, false)) //  長い名前はエラーする
		{
			Serial.println("Error preferences");
		}
		pref.putBool("monitorMode", monitorMode);

		pref.end();
	}

	void LoadSave(bool bSave = true)
	{
		Preferences pref;

		Serial.println("--- preferences ---");

		if (!pref.begin(PREF_FILENAME, false)) //  長い名前はエラーする
		{
			Serial.println("Error preferences");
		}
		if (bSave)
		{
			Serial.println("Save config");
			//pref.putString( "macroKey", macroKey );
			pref.putString("ssKey", ssKey);
			pref.putString("ssid", ssid);
			pref.putString("password", password);
			//pref.putString("googleHDN", googleHomeDevName);
			pref.putBool("enableIPv6", enableIPv6);
			pref.putInt("timespan", timespan);
			pref.putBool("monitorMode", monitorMode);
		}
		else
		{
			Serial.println("Load config");
			//macroKey = pref.getString( "macroKey" );
			ssKey = pref.getString("ssKey");
			ssid = pref.getString("ssid");
			password = pref.getString("password");
			//googleHomeDevName = pref.getString("googleHDN");
			googleHomeDevName = "";
			enableIPv6 = pref.getBool("enableIPv6", false);
			timespan = pref.getInt("timespan", 10);
			monitorMode = pref.getBool("monitorMode", true);
			serialNo = pref.getInt("SerialNo", 1000001);
			strcpy( g_mdnsName, "HumanRader" );
			strcat( g_mdnsName, String(serialNo).c_str() );
		}

		pref.end();

		//Serial.print("macroKey="); Serial.println(macroKey);
		Serial.println("ssKey="+ssKey);
		Serial.println("ssid="+ssid);
		//Serial.print("password="); Serial.println(password);
		//Serial.print("googleHomeDevName=");	Serial.println(googleHomeDevName);
	}

	int GetSerialNo()
	{
		if (serialNo == 0)
		{
			Preferences pref;
			if (!pref.begin(PREF_FILENAME, false)) //  長い名前はエラーする
			{
				Serial.println("Error preferences");
				return 0;
			}
			serialNo = pref.getInt("SerialNo", 0);
			pref.end();
		}
		return serialNo;
	}

	void SetSerialNo()
	{
		do
		{
			Serial.println("=========================");
			Serial.println("Now SerialNo = "+String(serialNo));
			Serial.println("ENTER to start ----------");
			delay(500);
		} while ( Serial.read() == -1);
		
		Serial.println("ENTER SerialNo in 10sec. (ex. 100001)");
		Serial.setTimeout(10000);
		String keyStr = Serial.readStringUntil('\n');
		if( keyStr == "" )
		{
			return;
		}
		serialNo = keyStr.toInt();
		Serial.println("SerialNo = "+String(serialNo));		
		Preferences pref;
		if( !pref.begin(PREF_FILENAME, false) )  //  長い名前はエラーする
		{
			Serial.println("Error preferences");
		}
		//pref.putString( "macroKey", macroKey );
		pref.putInt( "SerialNo", serialNo );
		//テスト用スプレッドシート
		pref.putString("ssKey", "1N9tjHy8aFPZGdrRRM4z09OV4JOuKe7PC0STU9wfK3KU");
		pref.end();
		Serial.println("Saved");
	}
};

_Setting Setting;