static bool ipv6Ready = false;
static String g_ipv4;
static String g_ipv6;

class WiFiMan
{
public:
public:
	static bool OnAPSTA()
	{
		return OnAP(WIFI_AP_STA);
	}
	static bool OnAP(wifi_mode_t mode = WIFI_AP)
	{
		Serial.println("<<<WiFi ON>>>");
		if (WiFi.status() == WL_CONNECTED)
		{
			Serial.println("WiFi connected.");
			return true;
		}
		//const char *ssid = "GenkiDeNya";
		Serial.print("AP SSID=");
		Serial.println(g_mdnsName);
		WiFi.mode(mode);
		IPAddress ip(192, 168, 222, 1);
		IPAddress subnet(255, 255, 255, 0);
		WiFi.softAP(g_mdnsName, "");
		delay(200);
		WiFi.softAPConfig(ip, ip, subnet);
		IPAddress myIP = WiFi.softAPIP();
		Serial.print("AP IP address: ");
		IPAddress myIP2 = myIP;	//こうしないと直接myIPをprintlnするとheapが壊れると出る
		Serial.println(myIP2);
		return true;	//戻りがboolなのに抜けていた
	}
	static void WiFiEvent(WiFiEvent_t event)
	{
		switch(event) 
		{
			/*
			case SYSTEM_EVENT_AP_START:
				//can set ap hostname here
				WiFi.softAPsetHostname(AP_SSID);
				//enable ap ipv6 here
				WiFi.softAPenableIpV6();
				break;
			*/

			case SYSTEM_EVENT_STA_START:
				//set sta hostname here
				//WiFi.setHostname("GenkiDeNya");
				break;
			case SYSTEM_EVENT_STA_CONNECTED:
				//enable sta ipv6 here
				Serial.println("Event STA connected");
				if( stg.enableIPv6 )
				{
					WiFi.enableIpV6();
				}
				break;
			case SYSTEM_EVENT_AP_STA_GOT_IP6:
				ipv6Ready = true;
				//both interfaces get the same event
				Serial.print("STA IPv6: "); Serial.println(WiFi.localIPv6());
				//Serial.print("AP IPv6: "); Serial.println(WiFi.softAPIPv6());
				break;
			/*
			case SYSTEM_EVENT_STA_GOT_IP:
				wifiOnConnect();
				wifi_connected = true;
				break;
			case SYSTEM_EVENT_STA_DISCONNECTED:
				wifi_connected = false;
				wifiOnDisconnect();
				break;
			*/
			default:
				break;
		}
	}
	static bool OnSTA(bool forceConnect = false, bool bMDNS = false, wifi_mode_t wifiMode = WIFI_STA)
	{
		Serial.println("<<<WiFi ON>>>");
		if (!forceConnect && WiFi.status() == WL_CONNECTED)
		{
			Serial.println("WiFi already connected. ");
			g_ipv4 = WiFi.localIP().toString();
			g_ipv6 = WiFi.localIPv6().toString();
			Serial.print("IPv4 address: "); Serial.println(g_ipv4);
			Serial.print("IPv6 address: "); Serial.println(g_ipv6);
			return true;
		}
		if( WiFi.status() == WL_CONNECTED )
		{
			Serial.println("WiFi disconnected");
			WiFi.disconnect(true);
		}
		Serial.print("Connect Wifi ");
		Serial.println(stg.ssid);
		
		//IPv6対応
		static bool alreadyOnEvent = false;
		if( !alreadyOnEvent )
		{
			WiFi.onEvent(WiFiEvent);
			alreadyOnEvent = true;
		}

		ipv6Ready = false;
		//WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);//新しいArduino IDEでは、これがあるとSTAでIPアドレスが取れない
		WiFi.setHostname(g_mdnsName);
		WiFi.mode(wifiMode);

		if( wifiMode == WIFI_AP_STA )
		{
			IPAddress ip(192, 168, 222, 1);
			IPAddress subnet(255, 255, 255, 0);
			WiFi.softAP(g_mdnsName, "");
			delay(200);
			WiFi.softAPConfig(ip, ip, subnet);
		}

		int retry = 3;//1回10秒待つので30秒
		do
		{
			WiFi.begin(stg.ssid.c_str(), stg.password.c_str());
		} while (WiFi.waitForConnectResult() != WL_CONNECTED && retry-- > 0);
		
		if(WiFi.status() != WL_CONNECTED)
		{
			Serial.println("Fail! IPv4");
			Buzzer.ERR();
			//ESP.restart(); どうするか呼び出し側に考えてもらう
			return false;
		}

		//IPv6アドレスが決まるまで待つ
		if( stg.enableIPv6 )
		{
			retry = 5;//5秒
			Serial.print("Wait IPv6 adr");
			do
			{
				Serial.print(".");
				delay(1000);
			} while ( !ipv6Ready && (retry-- > 0) );
			Serial.println("");
			if( !ipv6Ready )
			{
				Serial.println("Fail! IPv6");
				Buzzer.ERR();
				//ESP.restart(); どうするか呼び出し側に考えてもらう
				return false;
			}
		}
		Serial.println("WiFi Ready");
		g_ipv4 = WiFi.localIP().toString();
		g_ipv6 = WiFi.localIPv6().toString();
		Serial.print("IPv4 address: "); Serial.println(g_ipv4);
		Serial.print("IPv6 address: "); Serial.println(g_ipv6);

		//static const char mdnsName[32] = "denkidenya.";
		//strcpy( mdnsName, "denkidenya" );
		//strcat( mdnsName, stg.GetSerialNo().c_str() );

		if (bMDNS)
		{
			if (MDNS.begin(g_mdnsName) )
			{
				Serial.println("MDNS responder started");
			}
		}

		return true;
	}
	/*
	WiFiモデムの電源を切る
	*/
	static void Off()
	{
		Serial.println("<<<WiFi OFF>>>");
		if (WiFi.status() == WL_CONNECTED)
		{
			WiFi.disconnect();
			WiFi.mode(WIFI_OFF);
		}
	}
	/*
	WiFIモデムの電源を入れる
	*/
	static void On()
	{
		Serial.println("<<<WiFi ON>>>");
		WiFi.mode(WIFI_STA);
	}
	static float PingGoogle(int times = 1)
	{
		if(Ping.ping("script.google.com", times))
		{
			Serial.print("ping success ");
			float avg_time_ms = Ping.averageTime();
			Serial.print(avg_time_ms);
			Serial.println("ms");
			return avg_time_ms;
  		}
		else
		{
			Serial.println("ping error");
			return -1;
		}
	}
};