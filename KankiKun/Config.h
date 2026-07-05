/*
 * 参考
 * https://qazsedcftf.blogspot.com/2019/05/esp32arduino-post.html 
 */

#include <Preferences.h>
#include "UrlEncoder.h"

class Config
{
public:
  const char *ssidAp = "KankiKun";
  const char *passAp = "";  //パスワード無しにしないとSSIDでWiFiAPが見えない
  WiFiServer &server;
  String apiKey, ssid, password, place;
  int measureInter;
  int co2level1, co2level2;
  bool restart = false, saved = false;

  Config(WiFiServer &sv) : server(sv)
  {
  }

  void setup()
  {
    WiFi.mode(WIFI_AP);
    Serial.println(String("AP SSID=")+ssidAp);
    IPAddress ip(192, 168, 222, 1); //元気でニャーに合わせる
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAP(ssidAp, passAp);
    delay(200);
    WiFi.softAPConfig(ip, ip, subnet);
    IPAddress myIP = WiFi.softAPIP();
    Serial.print("AP IP address: ");
    Serial.println(myIP);

    server.begin();

    LoadSave(false);
  }
  void loop()
  {
    String line = "";
    char buf[257];
    int n;
    WiFiClient client = server.available();

    if (client)
    {
      Serial.println("***** Client access start *****");
      while (client.connected())
      {
        if (client.available())
        {
          line = client.readStringUntil('\n');
          Serial.println(line);

          if (line.length() == 1 && line[0] == '\r')
          {
            line = "";
            while (n = client.available())
            {
              char buf[256];
              if (n < 256)
              {
                client.readBytes(buf, n);
                buf[n] = 0;
              }
              else
              {
                client.readBytes(buf, 256);
                buf[256] = 0;
              }
              line += buf;
              Serial.println(line);
            }
            //------------------------------------
            String _apiKey, _ssid, _password, _place, _submit;
            int _measureInter;
            int _co2level1, _co2level2;
            SplitToken(line, _apiKey, _ssid, _password, _place, _measureInter, _co2level1, _co2level2, _submit);
            Serial.println("--- HTML param ---");
            Serial.print("apiKey=");
            Serial.println(_apiKey);
            Serial.print("ssid=");
            Serial.println(_ssid);
            Serial.print("password=");
            Serial.println(_password);
            Serial.print("place=");
            Serial.println(_place);
            Serial.print("measureInter=");
            Serial.println(_measureInter);
            Serial.print("co2level1=");
            Serial.println(_co2level1);
            Serial.print("co2level2=");
            Serial.println(_co2level2);
            Serial.print("submit=");
            Serial.println(_submit);
            if (_submit == "保存")
            {
              apiKey = _apiKey;
              ssid = _ssid;
              place = _place;
              measureInter = _measureInter;
              co2level1 = _co2level1;
              co2level2 = _co2level2;
              password = _password;
              LoadSave();
              saved = true;
            }
            if (_submit == "再起動")
            {
              restart = true;
            }

            SendResponse(client);
            Serial.println("Send HTML !!");
            saved = false;
            break;
          }
        }
      }
      delay(100);
      client.stop();
      Serial.println("Client Disconnected."); //
      Serial.println("--------------------------------------------------");
      if (restart)
      {
        ESP.restart();
      }
    }
  }
  void SendResponse(WiFiClient client)
  {
    client.println("HTTP/1.1 200 OK");
    client.println("Content-type:text/html");
    client.println();
    client.println(restart ? BuildRestartResponse() : BuildNormalResponse());
    Serial.println(" --- send responce --- ");
  }
  String BuildRestartResponse()
  {
    String html =
        "<!DOCTYPE html PUBLIC '-//W3C//DTD XHTML 1.0 Transitional//EN' 'http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd'>"
        "<html xmlns='http://www.w3.org/1999/xhtml'>"
        ""
        "<head>"
        "<meta content='text/html; charset=utf-8' http-equiv='Content-Type' />"
        "<title>換気くん</title>"
        "</head>"
        ""
        "<body>"
        "再起動しました。再度、設定画面を表示するには"
        "<ol>"
        " <li>電源に接続してから、すぐにリセットボタンを３秒以上押し続けます</li>"
        " <li>パソコンまたはスマートフォンで　WiFiアクセスポイント ESP_xxxxxx に接続します(xxxxxxは英数字)</li>"
        " <li>ブラウザで、http://192.168.4.1 にアクセスします</li>"
        "</ol>"
        "</body>"
        "</html>";
    return html;
  }

  String BuildNormalResponse()
  {
    String html =
        "<!DOCTYPE html PUBLIC '-//W3C//DTD XHTML 1.0 Transitional//EN' 'http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd'>"
        "<html xmlns='http://www.w3.org/1999/xhtml'>"
        "<head>"
        "<meta content='text/html; charset=utf-8' http-equiv='Content-Type' />"
        "<title>換気くん</title>"
        "</head>"
        "<body>"
        "この画面では、換気くんの計測結果を集計するための設定を行います&nbsp;"
        "<form method='post'>"
        "  <fieldset name='Group1'>"
        " <legend>ネットワーク</legend>"
        " インターネット接続に使うWiFi 802.11 b/g/nだけサポートしています<br />"
        " <table>"
        "   <tr>"
        "     <td align='right'>SSID</td>"
        "     <td> <input name='ssid' type='text' value='" +
        ssid + "' /></td>"
               "   </tr>"
               "   <tr>"
               "     <td align='right'>パスワード</td>"
               "     <td> <input name='password' type='password' value='" +
        password + "' /></td>"
                       "   </tr>"
                       " </table>"
                       " </fieldset>"
                       " <br />"
                       " <fieldset name='Group1'>"
                       " <legend>Google</legend>"
                       " 提供されたキーをここに貼り付けてください。コピー＆ペーストすると確実です。<br />"
                       " API Key&nbsp;"
                       " "
                       " <input name='apiKey' type='text' value='" +
        apiKey + "' style='width: 446px' /></fieldset>"
                 " <br />"
                 " <fieldset name='Group1'>"
                 " <legend>計測</legend>"
                 " 計測の情報を入力してください<br />"
                 " 場所の名前 "
                 " <input name='place' type='text' value='" +
        place + "' /><br />"
                " 計測間隔 "
                " <input name='measureInter' type='text' value='" +
        measureInter + "' /> 分<br />"
                " CO2警告Level1 "
                " <input name='co2level1' type='text' value='" +
        co2level1 + "' /> ppm<br />"
                " CO2警告Level2 "
                " <input name='co2level2' type='text' value='" +
        co2level2 + "' /> ppm<br />"
                      "</fieldset><br />"
                       " <br />"
                       " <input name='submit' type='submit' value='保存' />"
                       " <input name='submit' type='submit' value='再起動' />"
                       " </form>";
    if (saved)
    {
      html += "<br />保存しました";
    }
    html +=
        "</body>"
        ""
        "</html>";
    return html;
  }

  void SplitToken(String buf, String &apiKey, String &ssid, String &password, String &place, 
      int &measureInter, int &co2level1, int &co2level2, String &submit)
  {
    const char *sp = "&";
    char buffer[256];
    char *bufferP = buffer;
    buf.toCharArray(buffer, 256);
    char *tp;
    while ((tp = strtok(bufferP, sp)) != NULL)
    {
      bufferP = NULL;
      if (tp != NULL)
      {
        String tk = tp;
        if (tk.startsWith("apiKey="))
        {
          apiKey = tk.substring(7);
        }
        if (tk.startsWith("ssid="))
        {
          ssid = tk.substring(5);
        }
        if (tk.startsWith("password="))
        {
          password = tk.substring(9);
        }
        if (tk.startsWith("place="))
        {
          place = UrlEncoder::UrlDecode(tk.substring(6).c_str());
        }
        if (tk.startsWith("measureInter="))
        {
          measureInter = tk.substring(13).toInt();
        }
        if (tk.startsWith("co2level1="))
        {
          co2level1 = tk.substring(10).toInt();
        }
        if (tk.startsWith("co2level2="))
        {
          co2level2 = tk.substring(10).toInt();
        }
        if (tk.startsWith("submit="))
        {
          submit = UrlEncoder::UrlDecode(tk.substring(7).c_str());
        }
      }
    }
  }

  void LoadSave(bool bSave = true)
  {
    Preferences pref;

    Serial.println("--- preferences ---");

    if (!pref.begin("KankiKun.cnf", false)) //  長い名前はエラーする
    {
      Serial.println("Error preferences");
    }
    if (bSave)
    {
      Serial.println("Save config");
      pref.putString("apiKey", apiKey);
      pref.putString("ssid", ssid);
      pref.putString("password", password);
      pref.putString("place", place);
      pref.putInt("measureI", measureInter);
      pref.putInt("co2level1", co2level1);
      pref.putInt("co2level2", co2level2);
    }
    else
    {
      Serial.println("Load config");
      apiKey = pref.getString("apiKey");
      ssid = pref.getString("ssid");
      password = pref.getString("password");
      place = pref.getString("place");
      measureInter = pref.getInt("measureI", 60);
      co2level1 = pref.getInt("co2level1", 2000);
      co2level2 = pref.getInt("co2level2", 3000);
    }

    pref.end();

    Serial.println(String("apiKey=")+apiKey);
    Serial.println(String("ssid=")+ssid);
    Serial.println(String("password=")+password);
    Serial.println(String("place=")+place);
    Serial.println(String("measureInter=")+measureInter);
    Serial.println(String("co2level1=")+co2level1);
    Serial.println(String("co2level2=")+co2level2);
  }
};
