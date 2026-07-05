#define SCRIPT_ID "YOUR_SCRIPT_ID"

class GoogleAppScript
{
private:
  const char *ca =
      "-----BEGIN CERTIFICATE-----\n"
      "MIIEkjCCA3qgAwIBAgIQCgFBQgAAAVOFc2oLheynCDANBgkqhkiG9w0BAQsFADA/\n"
      "MSQwIgYDVQQKExtEaWdpdGFsIFNpZ25hdHVyZSBUcnVzdCBDby4xFzAVBgNVBAMT\n"
      "DkRTVCBSb290IENBIFgzMB4XDTE2MDMxNzE2NDA0NloXDTIxMDMxNzE2NDA0Nlow\n"
      "SjELMAkGA1UEBhMCVVMxFjAUBgNVBAoTDUxldCdzIEVuY3J5cHQxIzAhBgNVBAMT\n"
      "GkxldCdzIEVuY3J5cHQgQXV0aG9yaXR5IFgzMIIBIjANBgkqhkiG9w0BAQEFAAOC\n"
      "AQ8AMIIBCgKCAQEAnNMM8FrlLke3cl03g7NoYzDq1zUmGSXhvb418XCSL7e4S0EF\n"
      "q6meNQhY7LEqxGiHC6PjdeTm86dicbp5gWAf15Gan/PQeGdxyGkOlZHP/uaZ6WA8\n"
      "SMx+yk13EiSdRxta67nsHjcAHJyse6cF6s5K671B5TaYucv9bTyWaN8jKkKQDIZ0\n"
      "Z8h/pZq4UmEUEz9l6YKHy9v6Dlb2honzhT+Xhq+w3Brvaw2VFn3EK6BlspkENnWA\n"
      "a6xK8xuQSXgvopZPKiAlKQTGdMDQMc2PMTiVFrqoM7hD8bEfwzB/onkxEz0tNvjj\n"
      "/PIzark5McWvxI0NHWQWM6r6hCm21AvA2H3DkwIDAQABo4IBfTCCAXkwEgYDVR0T\n"
      "AQH/BAgwBgEB/wIBADAOBgNVHQ8BAf8EBAMCAYYwfwYIKwYBBQUHAQEEczBxMDIG\n"
      "CCsGAQUFBzABhiZodHRwOi8vaXNyZy50cnVzdGlkLm9jc3AuaWRlbnRydXN0LmNv\n"
      "bTA7BggrBgEFBQcwAoYvaHR0cDovL2FwcHMuaWRlbnRydXN0LmNvbS9yb290cy9k\n"
      "c3Ryb290Y2F4My5wN2MwHwYDVR0jBBgwFoAUxKexpHsscfrb4UuQdf/EFWCFiRAw\n"
      "VAYDVR0gBE0wSzAIBgZngQwBAgEwPwYLKwYBBAGC3xMBAQEwMDAuBggrBgEFBQcC\n"
      "ARYiaHR0cDovL2Nwcy5yb290LXgxLmxldHNlbmNyeXB0Lm9yZzA8BgNVHR8ENTAz\n"
      "MDGgL6AthitodHRwOi8vY3JsLmlkZW50cnVzdC5jb20vRFNUUk9PVENBWDNDUkwu\n"
      "Y3JsMB0GA1UdDgQWBBSoSmpjBH3duubRObemRWXv86jsoTANBgkqhkiG9w0BAQsF\n"
      "AAOCAQEA3TPXEfNjWDjdGBX7CVW+dla5cEilaUcne8IkCJLxWh9KEik3JHRRHGJo\n"
      "uM2VcGfl96S8TihRzZvoroed6ti6WqEBmtzw3Wodatg+VyOeph4EYpr/1wXKtx8/\n"
      "wApIvJSwtmVi4MFU5aMqrSDE6ea73Mj2tcMyo5jMd6jmeWUHK8so/joWUoHOUgwu\n"
      "X4Po1QYz+3dszkDqMp4fklxBwXRsW10KXzPMTZ+sOPAveyxindmjkW8lGy+QsRlG\n"
      "PfZ+G6Z6h7mjem0Y+iWlkYcV4PIWL1iwBi8saCbGS5jN2p8M+X+Q7UNKEkROb3N6\n"
      "KOqkqm57TH2H3eDJAkSnh6/DNFu0Qg==\n"
      "-----END CERTIFICATE-----\n";

public:
  bool setup()
  {
    Serial.println("Connect Wifi");
    Serial.print("SSID=");
    Serial.println(stg.ssid.c_str());
    Serial.print("PASS=");
    Serial.println(stg.password.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(stg.ssid.c_str(), stg.password.c_str());
    //delay(1000);
    while (WiFi.waitForConnectResult() != WL_CONNECTED)
    {
      Serial.println("Fail! connect...");
      delay(500);
      return false;
    }
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    return true;
  }

  bool Upload(String place, float frieza, float temp, float pres, bool first)
  {
    HTTPClient http;
    http.setTimeout(60000);

    Serial.println("Uploading...");
    const char* URL = "https://script.google.com/macros/s/" SCRIPT_ID "/exec";
    Serial.print("URL=");
    Serial.println(URL);
    //http.begin(URL, ca); なぜかCAがなくてもOKになった
    http.begin(URL);
    
    Serial.print("POST...\n");
    http.addHeader("Accept", "application/json");
    http.addHeader("Content-type", "application/json");
    JsonHelper json;
    json.Add("place", stg.place);
    json.Add("frieza", frieza );
    json.Add("temp", temp );
    json.Add("pres", pres);
    json.Add("spreadsheet", stg.ssKey);
    json.Add("first", first);
    String s = json.Result();
    Serial.println(s);
    int httpCode = http.POST(s);

    bool retCode = true;
    if (httpCode < 500 && httpCode > 0)
    {
      Serial.printf("POST... code: %d\n", httpCode);
      Serial.println("Success!");
    }
    else
    {
      Serial.printf("POST... code(%d) failed, error: %s\n", httpCode, http.errorToString(httpCode).c_str());
      Serial.println("Error!");
      retCode = false;
    }

    http.end();

    return retCode;
  }
};
