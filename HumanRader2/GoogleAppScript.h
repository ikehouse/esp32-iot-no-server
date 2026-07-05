#include "HTTPSRedirect.h"

#define SCRIPT_ID "YOUR_SCRIPT_ID"
#define HOST_ID "script.google.com"

class _GoogleAppScript
{
public:
  void setup()
  {
    Serial.println("Connect Wifi");
    Serial.print("SSID=");
    Serial.println(Setting.ssid.c_str());
    Serial.print("PASS=");
    Serial.println(Setting.password.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(Setting.ssid.c_str(), Setting.password.c_str());
    //delay(1000);
    while (WiFi.waitForConnectResult() != WL_CONNECTED)
    {
      Serial.println("Fail! Rebooting...");
      delay(500);
      ESP.restart();
    }
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  }

  void Upload( int serialNo, double activity, String ssKey, String status, String& cmp )
  {
    HTTPClient http;
    http.setTimeout(30000);

    Serial.println("Uploading...");
    http.begin("https://" HOST_ID "/macros/s/" SCRIPT_ID "/exec");  //証明書は不要になった
    
    Serial.println("POST...");
    http.addHeader("Accept", "application/json");
    http.addHeader("Content-type", "application/json");
    JsonHelper json;
    json.Add("serialNo", serialNo);
    json.Add("activity", activity, 4);
    json.Add("spreadsheet", ssKey);
    json.Add("status", status);
    json.Add("rec", cmp);
    Serial.println(json.Result());
    int httpCode = http.POST(json.Result());

    if (httpCode < 500 && httpCode > 0)
    {
      Serial.printf("POST... code: %d\n", httpCode);
      Serial.println("Success!");
    }
    else
    {
      Serial.printf("POST... code(%d) failed, error: %s\n", httpCode, http.errorToString(httpCode).c_str());
      Serial.println("Error!");
      ESP.restart();
    }

    http.end();
  }

  void GetParam( const char* paramName, String& value )
  {
    HTTPSRedirect* _http = new HTTPSRedirect(443);
    HTTPSRedirect& http = *_http;

    http.setPrintResponseBody(false);

    if( http.connect(HOST_ID, 443) == 1 )
    {
      String url("/macros/s/" SCRIPT_ID "/exec?p=");
      url += paramName;

      Serial.print("url=");
      Serial.println(url);

      Serial.print("GET...");
      if( http.GET(url, HOST_ID) )
      {
        int httpCode = http.getStatusCode();
        value = http.getResponseBody();
        Serial.printf(" code: %d\n", httpCode);
        Serial.printf(" Response: %s", value.c_str());
      }
      else
      {
        Serial.println("GET Error!");
      }
    }
    else
    {
      Serial.println("Connect Error!");
    }

    delete _http;
  }
};

_GoogleAppScript GoogleAppScript;
