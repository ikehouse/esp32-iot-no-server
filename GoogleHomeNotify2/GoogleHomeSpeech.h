#include "freertos/task.h"
#include <functional>

WebServer server(80);

#define MP3FILE "test.mp3"

class _GoogleHomeSpeech
{
public:
    static const char *ssid;
    static const char *password;
    // VoiceText Web API
    static const char *tts_url;
    static const char *tts_user;
    static const char *tts_pass;
    static const char *tts_parms;
    // google-home-notifier
    static GoogleHomeNotifier ghn;
    static const char *displayName;
    static bool setupOK;
    static String stockMp3;

    static void setup()
    {
        // WebServer
        if (!setupOK)
        {
            WiFi.mode(WIFI_STA);
            WiFi.begin(ssid, password);

            while (WiFi.status() != WL_CONNECTED)
            {
                delay(250);
                Serial.print(".");
            }
            Serial.println("");
            Serial.println("connected.");
            Serial.print("IP address: ");
            Serial.println(WiFi.localIP()); //Print the local IP

            Serial.println("connecting to Google Home...");
            if (ghn.device(displayName, "ja") != true)
            {
                Serial.println(ghn.getLastError());
                return;
            }
            Serial.print("found Google Home(");
            Serial.print(ghn.getIPAddress());
            Serial.print(":");
            Serial.print(ghn.getPort());
            Serial.println(")");

            server.on("/voice", handleVoice);
            server.on("/" MP3FILE, handlePlay);
            server.begin();
            xTaskCreatePinnedToCore(loop, "loop", 4096, NULL, 0, NULL, 1);
            setupOK = true;
        }
        else
        {
            Serial.println("already setup OK");
        }
    }
    static void loop(void *param)
    {
        while (true)
        {
            server.handleClient();
        }
    }
    static void handlePlay()
    {
        String path = server.uri();
        SPIFFS.begin();
        if (SPIFFS.exists(path))
        {
            Serial.println("handlePlay: sending " + path);
            File file = SPIFFS.open(path, "r");
            server.streamFile(file, "audio/mp3");
            file.close();
        }
        else
        {
            server.send(200, "text/html", String("<meta charset=\"utf-8\">") + "<h1>text2speech</h1><br>SPIFFS file not found:" + path);
        }
        SPIFFS.end();
    }
    static void handleVoice()
    {
        Serial.println("handleVoice start.");
        if (server.hasArg("text"))
        {
            String text = server.arg("text");
            text2speech(text);
            server.send(200, "text/html", String("<meta charset=\"utf-8\">") + "<h1>text2speech</h1><br>" + text);
        }
        Serial.println("handleVoice done.");
    }
    // text to speech
    static bool StockVoice(String text)
    {
        Serial.println("stock speech:" + text);

        if( stockMp3 == text )
        {
            return true;
        }
        /*
        File f = SPIFFS.open(String("/")+text, FILE_READ);
        if( f )
        {
            f.close();
            Serial.println("already exist file : "+ text);
            return true;
        }
        */

        bool ret = true;
        setup();

        if ((WiFi.status() == WL_CONNECTED))
        { //Check the current connection status

            HTTPClient http; // Initialize the client library
            size_t size = 0; // available streaming data size

            http.begin(tts_url); //Specify the URL

            Serial.println();
            Serial.println("Starting connection to tts server...");

            //request header for VoiceText Web API
            String auth = base64::encode(String(tts_user) + ":" + tts_pass);
            http.addHeader("Authorization", "Basic " + auth);
            http.addHeader("Content-Type", "application/x-www-form-urlencoded");
            String request = String("text=") + URLEncode(text.c_str()) + tts_parms;
            http.addHeader("Content-Length", String(request.length()));

            if (!SPIFFS.begin(true))
            {
                Serial.println("SPIFFS Mount Failed");
                return false;
            }
            File f = SPIFFS.open("/" MP3FILE, FILE_WRITE);
            if (f)
            {
                //Make the request
                int httpCode = http.POST(request);
                if (httpCode > 0)
                {
                    if (httpCode == HTTP_CODE_OK)
                    {
                        http.writeToStream(&f);
                        Serial.println("saved " + text);
                    }
                }
                else
                {
                    Serial.printf("[HTTP] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
                    ret = false;
                }
                f.close();
                stockMp3 = text;
            }
            else
            {
                Serial.println("SPIFFS open error!!");
                ret = false;
            }
            http.end();
            SPIFFS.end();
        }
        else
        {
            Serial.println("Error in WiFi connection");
            ret = false;
        }
        return ret;
    }
    static bool text2speech(String text)
    {
        /*
        if( !SPIFFS.exists( String("/")+text ) )
        {
            if( !StockVoice(text) )
            {
                return false;
            }
        }
        */

        if (!StockVoice(text))
        {
            return false;
        }

        bool ret = true;
        setup();
        if ((WiFi.status() == WL_CONNECTED))
        {
            String mp3url = "http://" + WiFi.localIP().toString() + "/" + URLEncode(MP3FILE);
            Serial.println("GoogleHomeNotifier.play() start");
            Serial.println(mp3url);
            if (ghn.play(mp3url.c_str()) != true)
            {
                Serial.print("GoogleHomeNotifier.play() error:");
                Serial.println(ghn.getLastError());
                ret = false;
            }
        }
        return ret;
    }

    static String URLEncode(const char *msg)
    {
        const char *hex = "0123456789ABCDEF";
        String encodedMsg = "";

        while (*msg != '\0')
        {
            if (('a' <= *msg && *msg <= 'z') || ('A' <= *msg && *msg <= 'Z') ||
                ('0' <= *msg && *msg <= '9') || *msg == '-' || *msg == '_' || *msg == '.' || *msg == '~')
            {
                encodedMsg += *msg;
            }
            else
            {
                encodedMsg += '%';
                encodedMsg += hex[*msg >> 4];
                encodedMsg += hex[*msg & 0xf];
            }
            msg++;
        }
        return encodedMsg;
    }
};

const char *_GoogleHomeSpeech::ssid = "YOUR_WIFI_SSID";
const char *_GoogleHomeSpeech::password = "YOUR_WIFI_PASSWORD";
const char *_GoogleHomeSpeech::tts_url = "https://api.voicetext.jp/v1/tts";
const char *_GoogleHomeSpeech::tts_user = "YOUR_VOICETEXT_API_KEY"; // 取得した VoiceText Web API のキー
const char *_GoogleHomeSpeech::tts_pass = "";                 // ここは空で良い
const char *_GoogleHomeSpeech::tts_parms = "&speaker=hikari&volume=100&speed=100&format=mp3";
const char *_GoogleHomeSpeech::displayName = "リビング"; // GoogleHomeの名前に変える
GoogleHomeNotifier _GoogleHomeSpeech::ghn;
bool _GoogleHomeSpeech::setupOK = false;
String _GoogleHomeSpeech::stockMp3;

_GoogleHomeSpeech GoogleHomeSpeech;