//Bibliotecas utilizadas
#include "base64.h"
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include "Preferences.h"

// preferencesから読み込むため空にしておきます
String ssid = "";
String password = "";

const char* myDomain = "script.google.com";
// ★ここを自分のGASデプロイURLに書き換えてください（/macros/s/〜/exec の部分）
String myScript = "/macros/s/YOUR_SCRIPT_ID/exec";
String myFilename = "";
String mimeType = "&mimetype=image/jpeg";
String myImage = "&data=";

int waitingTime = 30000;

#define START_HOUR 6
#define END_HOUR   17
#define INTERVAL_MIN 10

// Webサーバー（ポート80番）の定義
WebServer server(80);
Preferences preferences;

// ===================
// Select camera model
// ===================
#define CAMERA_MODEL_WROVER_KIT  // Has PSRAM
#include "camera_pins.h"

// 設定用Web画面のHTMLデータ
const char HTML_PAGE[] PROGMEM = 
"<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>ESP32-CAM Wi-Fi Setup</title>"
"<style>body{font-family:sans-serif;margin:20px;text-align:center;} input{width:90%;padding:10px;margin:10px 0;box-sizing:border-box;} button{padding:10px 20px;background:#007bff;color:#fff;border:none;border-radius:4px;}</style></head>"
"<body><h2>鳥の巣箱カメラ Wi-Fi設定</h2>"
"<form action='/save' method='POST'>"
"SSID:<br><input type='text' name='ssid' placeholder='ルーターのSSID' required><br>"
"PASSWORD:<br><input type='password' name='pass' placeholder='Wi-Fiパスワード'><br><br>"
"<button type='submit'>保存して再起動</button>"
"</form></body></html>";

void startSetupPortal();
void AdjustCamera();
void PrintCameraSensors();
bool CheckLapse();
void saveCapturedImage();
String urlencode(String str);

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  delay(10);

  // 1. 記憶しているWi-Fi設定を読み込む
  preferences.begin("wifi-config", true); // 読み込みモード
  ssid = preferences.getString("ssid", "");
  password = preferences.getString("password", "");
  preferences.end();

  WiFi.mode(WIFI_STA);
  
  bool connected = false;
  if (ssid != "") {
    Serial.println("Saved Wi-Fi found. Connecting to " + ssid);
    WiFi.begin(ssid.c_str(), password.c_str());
    
    // 最大30秒間、接続を試みる
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 60) {
      Serial.print(".");
      delay(500);
      attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      connected = true;
      Serial.println("\nConnected! IP Address: " + WiFi.localIP().toString());
    } else {
      Serial.println("\nFailed to connect to saved Wi-Fi.");
    }
  }

  // 2. Wi-Fiに繋がらなかった、または初回起動時は「Webサーバーモード」を起動
  if (!connected) {
    startSetupPortal();
    return; // セットアップ中は通常のループ処理（撮影）に行かせない
  }

  // --- これ以降はWi-Fi接続成功時のみ実行される ---
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 10;
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    delay(1000);
    ESP.restart();
    return;
  }
  AdjustCamera();
  PrintCameraSensors();

  configTime(9 * 3600L, 0, "ntp.nict.jp", "time.google.com");
  Serial.print("Waiting for NTP time sync");
  struct tm timeInfo;
  while (!getLocalTime(&timeInfo)) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nTime synced!");
}

// 設定画面（ポータル）用の処理
void startSetupPortal() {
  // 自身をアクセスポイント（ルーター）化
  WiFi.mode(WIFI_AP);
  IPAddress ip(192, 168, 222, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAP("ESP32-CAM-Setup", "");
  WiFi.softAPConfig(ip, ip, subnet);
  
  Serial.println("--- Wi-Fi Setup Portal Started ---");
  Serial.print("Connect to Wi-Fi: ");
  Serial.println("ESP32-CAM-Setup");
  Serial.print("Open Browser and go to: ");
  Serial.println(WiFi.softAPIP()); // 通常は 192.168.4.1

  // ルーティング設定
  server.on("/", []() {
    server.send(200, "text/html", HTML_PAGE);
  });

  server.on("/save", []() {
    String req_ssid = server.arg("ssid");
    String req_pass = server.arg("pass");

    // 入力された設定をフラッシュメモリに保存
    preferences.begin("wifi-config", false);
    preferences.putString("ssid", req_ssid);
    preferences.putString("password", req_pass);
    preferences.end();

    server.send(200, "text/html", "<h2>Settings Saved! ESP32-CAM will restart in 3 seconds...</h2>");
    delay(3000);
    ESP.restart(); // 再起動
  });

  server.begin();

  while (true) {
    server.handleClient();
    delay(10);
  }
}

static int print_reg(char * p, sensor_t * s, uint16_t reg, uint32_t mask){
    return sprintf(p, "\"0x%x\":%u,", reg, s->get_reg(s, reg, mask));
}

void AdjustCamera()
{
  sensor_t *s = esp_camera_sensor_get();
  s->set_vflip( s, 1 );
  s->set_hmirror( s, 1 );
}

void PrintCameraSensors()
{
    static char json_response[1024];
    sensor_t *s = esp_camera_sensor_get();
    char *p = json_response;
    *p++ = '{';

    if(s->id.PID == OV5640_PID || s->id.PID == OV3660_PID){
        for(int reg = 0x3400; reg < 0x3406; reg+=2){
            p+=print_reg(p, s, reg, 0xFFF);
        }
        p+=print_reg(p, s, 0x3406, 0xFF);
        p+=print_reg(p, s, 0x3500, 0xFFFF0);
        p+=print_reg(p, s, 0x3503, 0xFF);
        p+=print_reg(p, s, 0x350a, 0x3FF);
        p+=print_reg(p, s, 0x350c, 0xFFFF);

        for(int reg = 0x5480; reg <= 0x5490; reg++){
            p+=print_reg(p, s, reg, 0xFF);
        }
        for(int reg = 0x5380; reg <= 0x538b; reg++){
            p+=print_reg(p, s, reg, 0xFF);
        }
        for(int reg = 0x5580; reg < 0x558a; reg++){
            p+=print_reg(p, s, reg, 0xFF);
        }
        p+=print_reg(p, s, 0x558a, 0x1FF);
    } else if(s->id.PID == OV2640_PID){
        p+=print_reg(p, s, 0xd3, 0xFF);
        p+=print_reg(p, s, 0x111, 0xFF);
        p+=print_reg(p, s, 0x132, 0xFF);
    }

    p += sprintf(p, "\"xclk\":%u,\n", s->xclk_freq_hz / 1000000);
    p += sprintf(p, "\"pixformat\":%u,\n", s->pixformat);
    p += sprintf(p, "\"framesize\":%u,\n", s->status.framesize);
    p += sprintf(p, "\"quality\":%u,\n", s->status.quality);
    p += sprintf(p, "\"brightness\":%d,\n", s->status.brightness);
    p += sprintf(p, "\"contrast\":%d,\n", s->status.contrast);
    p += sprintf(p, "\"saturation\":%d\n,", s->status.saturation);
    p += sprintf(p, "\"sharpness\":%d\n,", s->status.sharpness);
    p += sprintf(p, "\"special_effect\":%u,\n", s->status.special_effect);
    p += sprintf(p, "\"wb_mode\":%u,\n", s->status.wb_mode);
    p += sprintf(p, "\"awb\":%u,\n", s->status.awb);
    p += sprintf(p, "\"awb_gain\":%u,\n", s->status.awb_gain);
    p += sprintf(p, "\"aec\":%u,\n", s->status.aec);
    p += sprintf(p, "\"aec2\":%u,\n", s->status.aec2);
    p += sprintf(p, "\"ae_level\":%d,\n", s->status.ae_level);
    p += sprintf(p, "\"aec_value\":%u,\n", s->status.aec_value);
    p += sprintf(p, "\"agc\":%u,\n", s->status.agc);
    p += sprintf(p, "\"agc_gain\":%u,\n", s->status.agc_gain);
    p += sprintf(p, "\"gainceiling\":%u,\n", s->status.gainceiling);
    p += sprintf(p, "\"bpc\":%u,\n", s->status.bpc);
    p += sprintf(p, "\"wpc\":%u,\n", s->status.wpc);
    p += sprintf(p, "\"raw_gma\":%u,\n", s->status.raw_gma);
    p += sprintf(p, "\"lenc\":%u,\n", s->status.lenc);
    p += sprintf(p, "\"hmirror\":%u,\n", s->status.hmirror);
    p += sprintf(p, "\"dcw\":%u,\n", s->status.dcw);
    p += sprintf(p, "\"colorbar\":%u\n", s->status.colorbar);
    *p++ = '}';
    *p++ = 0;
    Serial.println(json_response);
}

void loop() {
  if (CheckLapse()) {
    saveCapturedImage();
  }
  delay(1000 * 30);
}

bool CheckLapse() {
  struct tm timeInfo;
  if (!getLocalTime(&timeInfo)) {
    Serial.println("Failed to obtain time");
    return false;
  }

  char timeStr[20];
  timeStr[0] = '\0';
  strftime(timeStr, sizeof(timeStr), "%Y/%m/%d %H:%M:%S", &timeInfo);
  Serial.println(timeStr);

  if (timeInfo.tm_hour < START_HOUR || timeInfo.tm_hour > END_HOUR) {
    Serial.println("Out of operating hours");
    return false; 
  }

  if (timeInfo.tm_min % INTERVAL_MIN == 0) {
    static int lastShotMin = -1;
    static int lastShotHour = -1;
    
    if (timeInfo.tm_min != lastShotMin || timeInfo.tm_hour != lastShotHour) {
      lastShotMin = timeInfo.tm_min;
      lastShotHour = timeInfo.tm_hour;

      char nameBuf[40];
      sprintf(nameBuf, "filename=ESP32-CAM_%02d%02d.jpg", timeInfo.tm_hour, timeInfo.tm_min);
      myFilename = String(nameBuf);

      Serial.println(">>> Time to take photo: " + myFilename);
      return true;
    }
  }
  return false;
}

void saveCapturedImage() {
  Serial.println("Connect to " + String(myDomain));
  WiFiClientSecure client;
  client.setInsecure();

  if (client.connect(myDomain, 443)) {
    Serial.println("Connection successful");
    
    camera_fb_t* fb = NULL;
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture 1 failed");
      delay(1000);
      ESP.restart();
      return;
    }
    esp_camera_fb_return(fb);

    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture 2 failed");
      delay(1000);
      ESP.restart();
      return;
    }

    String imageFile = base64::encode(fb->buf, fb->len);
    imageFile = urlencode(imageFile);
    
    String Data = myFilename + mimeType + myImage;
    memset( fb->buf, 0, fb->len );
    esp_camera_fb_return(fb);

    Serial.println("Send a captured image to Google Drive.");
    client.println("POST " + myScript + " HTTP/1.1");
    client.println("Host: " + String(myDomain));
    client.println("Content-Length: " + String(Data.length() + imageFile.length()));
    client.println("Content-Type: application/x-www-form-urlencoded");
    client.println();

    client.print(Data);
    int Index;
    for (Index = 0; Index < imageFile.length(); Index = Index + 1000) {
      client.print(imageFile.substring(Index, Index + 1000));
    }

    Serial.println("Waiting for response.");
    long int StartTime = millis();
    while (!client.available()) {
      Serial.print(".");
      delay(100);
      if ((StartTime + waitingTime) < millis()) {
        Serial.println();
        Serial.println("No response.");
        break;
      }
    }
    Serial.println();
    while (client.available()) {
      Serial.print(char(client.read()));
    }
  } else {
    Serial.println("Connected to " + String(myDomain) + " failed.");
  }
  client.stop();
}

String urlencode(String str) {
  String encodedString = "";
  char c;
  char code0;
  char code1;
  for (int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (c == ' ') {
      encodedString += '+';
    } else if (isalnum(c)) {
      encodedString += c;
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) {
        code1 = (c & 0xf) - 10 + 'A';
      }
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9) {
        code0 = c - 10 + 'A';
      }
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
    }
    yield();
  }
  return encodedString;
}
