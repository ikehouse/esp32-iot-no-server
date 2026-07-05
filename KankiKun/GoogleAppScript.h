class GoogleAppScript
{
private:

public:
  void setup()
  {
    Serial.println("Connect Wifi");
    Serial.print("SSID=");
    Serial.println(cfg.ssid.c_str());
    Serial.print("PASS=");
    Serial.println(cfg.password.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.ssid.c_str(), cfg.password.c_str());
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

  void Upload(String place, float pressure, float temperature, float humidity, float co2)
  {
    HTTPClient http;
    http.setTimeout(60000);

    Serial.print("Uploading...");
    //AppScriptは換気くんの中にある
    http.begin("https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec");  //caは不要、httpsで判断される
    Serial.print("POST...\n");
    http.addHeader("Accept", "application/json");
    http.addHeader("Content-type", "application/json");
    String s = "{\"place\": \"" + place + "\", \"pressure\": " + String(pressure) + ", \"temperature\": " + String(temperature) + ", \"humidity\": " + String(humidity) + ", \"co2\": " + String(co2) +", \"spreadsheet\": \"" + cfg.apiKey + "\"}\r\n";
    Serial.println(s);
    int httpCode = http.POST(s);

    if (httpCode < 500 && httpCode > 0)
    {
      Serial.printf("POST... code: %d\n", httpCode);
      Serial.println("Success!");
      buzzer.OK();
    }
    else
    {
      Serial.printf("POST... code(%d) failed, error: %s\n", httpCode, http.errorToString(httpCode).c_str());
      Serial.println("Error!");
      buzzer.ERR();
      ESP.restart();
    }

    http.end();
  }
};
