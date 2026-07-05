RTC_DATA_ATTR int serialNo = 1;
RTC_DATA_ATTR char g_mdnsName[32];

#define	APP_NAME	"TempKun"
const char* preferencesFile = APP_NAME ".cnf";
const char* spreadSheet = "YOUR_SPREADSHEET_ID";

class Setting
{
public:
	String ssid, password;
	String ssKey;
	String place;
	bool enableIPv6;
	int interval;

public:
	void load()
	{
		LoadSave(false);
	}
	void save()
	{
		LoadSave(true);
	}
	void LoadSave(bool bSave = true)
	{
		Preferences pref;

		Serial.println("--- preferences ---");

		if (!pref.begin(preferencesFile, false)) //  長い名前はエラーする
		{
			Serial.println("Error preferences");
		}
		if (bSave)
		{
			Serial.println("Save config");
			pref.putString("ssKey", ssKey);
			pref.putString("ssid", ssid);
			pref.putString("password", password);
			pref.putString("place", place);
			pref.putBool("enableIPv6", enableIPv6);
			pref.putInt("interval", interval);
		}
		else
		{
			Serial.println("Load config");
			ssKey = pref.getString("ssKey", spreadSheet);
			ssid = pref.getString("ssid");
			password = pref.getString("password");
			place = pref.getString("place");
			enableIPv6 = pref.getBool("enableIPv6", false);
			interval = pref.getInt("interval", 60);
			serialNo = pref.getInt("SerialNo", 1);
			strcpy( g_mdnsName, APP_NAME "-" );
			strcat( g_mdnsName, String(serialNo).c_str() );
		}

		pref.end();

		Serial.println("ssKey="+ssKey);
		Serial.println("ssid="+ssid);
	}

	int GetSerialNo()
	{
		if (serialNo == 0)
		{
			Preferences pref;
			if (!pref.begin(preferencesFile, false)) //  長い名前はエラーする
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
		if( !pref.begin(preferencesFile, false) )  //  長い名前はエラーする
		{
			Serial.println("Error preferences");
		}
		pref.putInt( "SerialNo", serialNo );
		//テスト用スプレッドシート
		pref.putString("ssKey", spreadSheet);
		pref.end();
		Serial.println("Saved");
	}
	const char* mdnsName()
	{
		return g_mdnsName;
	}
};
