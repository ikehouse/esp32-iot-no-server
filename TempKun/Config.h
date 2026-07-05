static String ssidList;
static String macAddress;

class Config
{
private:
public:

	static void GetMacAddress()
	{
		uint8_t baseMac[6];
		esp_read_mac(baseMac, ESP_MAC_WIFI_STA);
		char baseMacChr[18] = {0};
		sprintf(baseMacChr, "%02X:%02X:%02X:%02X:%02X:%02X", baseMac[0], baseMac[1], baseMac[2], baseMac[3], baseMac[4], baseMac[5]);
		macAddress = baseMacChr;
	}
	static void ScanSSID()
	{
		//WiFi.mode(WIFI_STA);
    	WiFi.disconnect();
    	delay(100);
		int n = WiFi.scanNetworks();
		ssidList = "";
		for (int i = 0; i < n; ++i) 
		{
            ssidList += "<option value='";
			ssidList += WiFi.SSID(i);
			ssidList += "' ";
			if( WiFi.SSID(i) == stg.ssid )
			{
				ssidList += "selected";
			}
			ssidList += ">";
			ssidList += WiFi.SSID(i);
			ssidList += " (";
			ssidList += WiFi.RSSI(i);
			ssidList += "db)";
			ssidList += (WiFi.encryptionType(i) == WIFI_AUTH_OPEN)?" ":"*";
			ssidList += "</option>";
            delay(10);
        }
	}
	static void setup()
	{
		stg.LoadSave(false);

		ScanSSID();
		GetMacAddress();

		WiFiMan::OnAPSTA();
		server.on("/", handleRoot);
		server.on("/restart", handleRestart);
		//server.on("/expert", handleExpert);
		server.on("/firm", handleFirmUpdateLogon);
		server.on("/firm/8hjk7q9RVpTNvNX", handleSelectBin);
		server.on("/firm/update", HTTP_POST, handleFirmUpdate1, handleFirmUpdate2);
		server.onNotFound(handleNotFound);
		server.begin();
	}

	static int loop()
	{
		server.handleClient();
		return -1;//マイナスはdelayで待ち合わせ、引っかかりのため1ミリにする
	}

	static void PrintArgs()
	{
		String msg;
		msg += "URI: ";
		msg += server.uri();
		msg += "\nMethod: ";
		msg += (server.method() == HTTP_GET) ? "GET" : "POST";
		msg += "\nArguments: ";
		msg += server.args();
		msg += "\n";
		for (uint8_t i = 0; i < server.args(); i++)
		{
			msg += " " + server.argName(i) + ": " + server.arg(i) + "\n";
		}
		Serial.println(msg);
	}

	static String GetArg(const char *name)
	{
		for (uint8_t i = 0; i < server.args(); i++)
		{
			if (server.argName(i) == name)
			{
				return server.arg(i);
			}
		}
		return "";
	}

	static void handleRestart()
	{
		Serial.println("Called handleRoot");
		PrintArgs();
		String html =
				"<!DOCTYPE html PUBLIC '-//W3C//DTD XHTML 1.0 Transitional//EN' 'http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd'>"
				"<html xmlns='http://www.w3.org/1999/xhtml'>"
				""
				"<head>"
				"<meta content='text/html; charset=utf-8' http-equiv='Content-Type' />"
				"<meta name='viewport' content='width=device-width,initial-scale=1'>"
				"<title>PostNotify</title>"
				"</head>"
				""
				"<body>"
				"再起動しました。再度、設定画面を表示するには"
				"<ol>"
				" <li>電源ON+設定ボタンを押しながら5秒待ちます</li>"
				" <li>ピ～ッと長音が鳴ったら設定モードになります</li>"
				" <li>パソコンまたはスマートフォンで　WiFiアクセスポイント " APP_NAME "-(シリアル番号) に接続します</li>"
				" <li>ブラウザで、http://192.168.222.1 にアクセスします</li>"
				"</ol>"
				"</body>"
				"</html>";
		//server.sendHeader("Connection", "close");
		server.send(200, "text/html", html);
		//delay(1000);
		ESP.restart();
	}

	static void handleRoot()
	{
		Serial.println("Called handleRoot");
		PrintArgs();
		bool saved = false;
		String wifiTestMsg = "テストは数十秒かかることがあります。<br>またWiFi接続が切れることがあります<br>";
		if (server.method() == HTTP_POST)
		{
			if (GetArg("submit") == "保存")
			{
				stg.ssid = GetArg("ssid");
				stg.ssid.trim();
				stg.password = GetArg("password");
				stg.password.trim();
				stg.ssKey = GetArg("ssKey");
				stg.ssKey.trim();
				Serial.println("ipv6support="+GetArg("ipv6support"));
				stg.enableIPv6 = GetArg("ipv6support")=="1";
				stg.place = GetArg("place");
				stg.interval = GetArg("interval").toInt();
				stg.LoadSave();
				saved = true;
			}
			else if (GetArg("submit") == "再SCAN")
			{
				ScanSSID();
			}
			else if (GetArg("submit") == "WiFi接続テスト")
			{
				stg.ssid = GetArg("ssid");
				stg.password = GetArg("password");
				stg.ssKey = GetArg("ssKey");
				stg.enableIPv6 = GetArg("ipv6support")=="1";
				if( WiFiMan::OnSTA(true, false, WIFI_AP_STA) )
				{
					wifiTestMsg += "WiFi接続成功";
					if( WiFiMan::PingGoogle(3) != -1 )
					{
						wifiTestMsg += "　インターネット接続成功";
						Buzzer.OK2();
					}
					else
					{
						wifiTestMsg += "　インターネット接続失敗";
						Buzzer.ERR2();
					}
				}
				else
				{
					wifiTestMsg += "WiFi接続失敗";
					Buzzer.ERR2();
				}
				wifiTestMsg += "<br>IPv4="+WiFi.localIP().toString();
				wifiTestMsg += "<br>IPv6="+WiFi.localIPv6().toString();
			}
			else
			{
				server.sendHeader("Location", "/restart");
				server.send(302, "text/plain", "");
				delay(1000);
				return;
			}
		}
		else if( server.method() == HTTP_GET )
		{
			String ssid = GetArg("ssid"); if( ssid != "" ) stg.ssid = ssid;
			String password = GetArg("passwd"); if( password != "" ) stg.password = password;
			String ssKey = GetArg("sskey"); if( ssKey != "" ) stg.ssKey = ssKey;
			String place = GetArg("place"); if( place != "" ) stg.place = place;
			String interval = GetArg("interval"); if( interval != "" ) stg.interval = interval.toInt();
		}

		String html =
				"<!DOCTYPE html PUBLIC '-//W3C//DTD XHTML 1.0 Transitional//EN' 'http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd'>"
				"<html xmlns='http://www.w3.org/1999/xhtml'>"
				"<head>"
				"<meta content='text/html; charset=utf-8' http-equiv='Content-Type' />"
				"<meta name='viewport' content='width=device-width,initial-scale=1' />"
				"<title>" APP_NAME "</title>"
				"<script type='text/javascript'> "
				"function confirmWiFiTest(){"
				"	if( document.form1.submit.value != 'WiFi接続テスト' ){"
				"		return true;"
				"   }"
				"	if(window.confirm('テストには時間がかかる場合があります。実行しますか？')){"
				"		return true;"
				"	}"
				"	else{"
				"		window.alert('キャンセルしました');"
				"		return false;"
				"	}"
				"}"
				"</script>"
				"</head>"
				"<body>"
				"この画面では、" APP_NAME "の設定を行います。<br />"
				"シリアル番号:SN" +
				String(serialNo) +
				"   <a href='/firm'>ファーム書き換え</a><br />"
				"<form method='post' onsubmit='return confirmWiFiTest()'>"
				"  <fieldset name='network'>"
				" <legend>ネットワーク</legend>"
				" インターネット接続に使うWiFi 802.11 b/g/nだけサポートしています<br />"
				" <table>"
				"   <tr>"
				"     <td align='right'>SSID候補</td>"
				"     <td><select id='ssidlist' onchange='select_ssid()'>"
				+ssidList+
				"     </select>"
				" 	  <input name='submit' type='submit' value='再SCAN' id='btnScanWiFi' />"
				"</td>"
				"<script type='text/javascript'>"
				"  function select_ssid(){"
				"    var ssid = document.getElementById('ssid');"
				"    var ssidlist = document.getElementById('ssidlist');"
				"    ssid.value = ssidlist.value;"
				"  }"
				"</script>"
				"   </tr>"
				"   <tr>"
				"     <td align='right'>SSID</td>"
				"     <td><input id='ssid' name='ssid' type='text' value='"
				+stg.ssid+
				"'    /></td>"
				"   </tr>"
				"   <tr>"
				"     <td align='right'>パスワード</td>"
				"     <td> " 
				"     <input name='password' type='text' value='" +
				stg.password + "' /></td>"
				"   </tr>"
				"   <tr>"
				" 	  <td></td>"
				" 	  <td><input type='checkbox' name='ipv6support' value='1' " + (stg.enableIPv6 ? "checked" : "") + ">IPv6有効</td>"
				"   </tr>"
				"   <tr>"
				" 	  <td><input name='submit' type='submit' value='WiFi接続テスト' id='btnTestWiFi' /></td>"
				" 	  <td>" +wifiTestMsg+ "</td>" +
				"   </tr>"
				" </table>"
				"MACアドレスは"+macAddress+"です"
				" </fieldset>"
				//" <br />"
				" <fieldset name='google'>"
				" <legend>ストレージ</legend>"
				" 提供されたキーをここに貼り付けてください。<br />"
				" コピー＆ペーストすると確実です。<br />"
				" 複数台の記録を１つにまとめるには同じキーにしてください<br />"
				" <table>"
				"  <tr>"
				"    <td><input name='ssKey' type='text' value='" +
				stg.ssKey + "' style='width: 30em' /></td>"
				"  </tr>"
				" </table>"
				" </fieldset>"
				//" <br />"
				" <br />"
				" <fieldset name='place'>"
				" <legend>設置</legend>"
				" 設置場所を入力してください（例：DS110）<br />"
				" <table>"
				"  <tr>"
				"    <td align='right'>設置場所</td>"
				"    <td><input name='place' type='text' value='" +
				stg.place + "' /></td>"
				"  </tr>"
				"  <tr>"
				"    <td align='right'>通知間隔(分)</td>"
				"    <td><input name='interval' type='text' value='" +
				String(stg.interval) + "' /></td>"
				"  </tr>"
				" </table>"
				" </fieldset>"
				" <br />" +
				" <input name='submit' type='submit' value='保存' />"
				" <input name='submit' type='submit' value='再起動' />"
				" </form>"
				+(saved ? String("<script>window.onpageshow = function() {alert('保存しました');}</script>") : String("") )+
				"</body>"
				"</html>";
		//server.sendHeader("Connection", "close");
		server.send(200, "text/html", html);
		//delay(1000);
	}

	static void handleFirmUpdateLogon()
	{
		Serial.println("Called handleFirmUpdateLogon");
		PrintArgs();
		const char *html =
				"<form method='post'>"
				"<table width='20%' bgcolor='A09F9F' align='center'>"
				"<tr>"
				"<td colspan=2>"
				"<center><font size=4><b>" APP_NAME " Login Page</b></font></center>"
				"<br>"
				"</td>"
				"<br>"
				"<br>"
				"</tr>"
				"<td>Username:</td>"
				"<td><input type='text' size=25 name='userid'><br></td>"
				"</tr>"
				"<br>"
				"<br>"
				"<tr>"
				"<td>Password:</td>"
				"<td><input type='Password' size=25 name='pwd'><br></td>"
				"<br>"
				"<br>"
				"</tr>"
				"<tr>"
				"<td><input name='submit' type='submit' value='Login'></td>"
				"</tr>"
				"</table>"
				"</form>";

		if (server.method() == HTTP_POST)
		{
			if (GetArg("submit") == "Login" && GetArg("userid") == APP_NAME && GetArg("pwd") == APP_NAME "!!!")
			{
				Serial.println("set redirect");
				server.sendHeader("Location", "/firm/8hjk7q9RVpTNvNX");
				server.send(302, "text/html", html);
				//delay(1000);
			}
		}
		else
		{
			//server.sendHeader("Connection", "close");
			server.send(200, "text/html", html);
			//delay(1000);
		}
	}

	static void handleSelectBin()
	{
		String html =
				//String(jQuery)+
				"<script src='https://ajax.googleapis.com/ajax/libs/jquery/3.2.1/jquery.min.js'></script>"
				"<form method='POST' action='#' enctype='multipart/form-data' id='upload_form'>"
				"<input type='file' name='update'>"
				"<input type='submit' value='Update'>"
				"</form>"
				"<div id='prg'>progress: 0%</div>"
				"<script>"
				"$('form').submit(function(e){"
				"e.preventDefault();"
				"var form = $('#upload_form')[0];"
				"var data = new FormData(form);"
				" $.ajax({"
				"url: '/firm/update',"
				"type: 'POST',"
				"data: data,"
				"contentType: false,"
				"processData:false,"
				"xhr: function() {"
				"var xhr = new window.XMLHttpRequest();"
				"xhr.upload.addEventListener('progress', function(evt) {"
				"if (evt.lengthComputable) {"
				"var per = evt.loaded / evt.total;"
				"$('#prg').html('progress: ' + Math.round(per*100) + '%');"
				"}"
				"}, false);"
				"return xhr;"
				"},"
				"success:function(d, s) {"
				"console.log('success!')"
				"},"
				"error: function (a, b, c) {"
				"}"
				"});"
				"});"
				"</script>";
		//server.sendHeader("Connection", "close");
		server.send(200, "text/html", html);
		//delay(1000);
	}

	static void handleFirmUpdate1()
	{
		//server.sendHeader("Connection", "close");
		server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
		//delay(1000);
		ESP.restart();
	}

	static void handleFirmUpdate2()
	{
		HTTPUpload &upload = server.upload();
		if (upload.status == UPLOAD_FILE_START)
		{
			Serial.printf("Update: %s\n", upload.filename.c_str());
			if (!Update.begin(UPDATE_SIZE_UNKNOWN))
			{ //start with max available size
				Update.printError(Serial);
			}
		}
		else if (upload.status == UPLOAD_FILE_WRITE)
		{
			/* flashing firmware to ESP*/
			if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
			{
				Update.printError(Serial);
			}
		}
		else if (upload.status == UPLOAD_FILE_END)
		{
			if (Update.end(true))
			{ //true to set the size to the current progress
				Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
			}
			else
			{
				Update.printError(Serial);
			}
		}
	}

	static void handleNotFound()
	{
		server.send(404, "text/plain", "File Not Found");
		//delay(1000);
	}
};
