// 使用ライブラリ
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "Base64.h"
#include "esp_camera.h"
#include <ESP32Servo.h>

// Wi-Fi接続用データ
const char* ssid = "YOUR_WIFI_SSID";          // 【★変更要】
const char* password = "YOUR_WIFI_PASSWORD";  // 【★変更要】
const char* myDomain = "script.google.com";
String myScript = "/macros/s/YOUR_GAS_DEPLOYMENT_KEY/exec";  // 【★変更要】GASのデプロイキーに置き換える
//String myFilename = "filename=ESP32-CAM.png";
String myFilename = "filename=wattMeter.jpg";
//String mimeType = "&mimetype=image/png";
String mimeType = "&mimetype=image/jpeg";
String myImage = "&data=";

int waitingTime = 30000;  // GASからの応答を30秒待つ

// ===================
// Select camera model
// ===================
//#define CAMERA_MODEL_WROVER_KIT  // Has PSRAM
//#define CAMERA_MODEL_ESP_EYE // Has PSRAM
//#define CAMERA_MODEL_ESP32S3_EYE // Has PSRAM
//#define CAMERA_MODEL_M5STACK_PSRAM // Has PSRAM
//#define CAMERA_MODEL_M5STACK_V2_PSRAM // M5Camera version B Has PSRAM
//#define CAMERA_MODEL_M5STACK_WIDE // Has PSRAM
//#define CAMERA_MODEL_M5STACK_ESP32CAM // No PSRAM
//#define CAMERA_MODEL_M5STACK_UNITCAM // No PSRAM
#define CAMERA_MODEL_AI_THINKER  // Has PSRAM
//#define CAMERA_MODEL_TTGO_T_JOURNAL // No PSRAM
//#define CAMERA_MODEL_XIAO_ESP32S3 // Has PSRAM
// ** Espressif Internal Boards **
//#define CAMERA_MODEL_ESP32_CAM_BOARD
//#define CAMERA_MODEL_ESP32S2_CAM_BOARD
//#define CAMERA_MODEL_ESP32S3_CAM_LCD
//#define CAMERA_MODEL_DFRobot_FireBeetle2_ESP32S3 // Has PSRAM
//#define CAMERA_MODEL_DFRobot_Romeo_ESP32S3 // Has PSRAM
#include "camera_pins.h"

/*
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
*/

void SetConfig(camera_config_t& config, pixformat_t fmt, framesize_t fsize) {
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = fmt;
  config.frame_size = fsize;  // UXGA|SXGA|XGA|SVGA|VGA|CIF|QVGA|HQVGA|QQVGA
  config.jpeg_quality = 10;
  config.fb_count = 1;
}

#define KWH_DEG1  5
#define KWH_DEG2  19
Servo kwhServo;  // create servo object to control a servo
void PushWattButton()
{
  Serial.println("Push WATT button");
  kwhServo.write(KWH_DEG1);
  delay(300);
  kwhServo.write(KWH_DEG2);
  delay(1000);
}

#define RESET_DEG1  29
#define RESET_DEG2  12
Servo resetServo;
void PushResetButton()
{
  Serial.println("Push RESET button");
  resetServo.write(RESET_DEG1);
  delay(3000);
  resetServo.write(RESET_DEG2);
  delay(1000);
}


void setupNormal() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  delay(1000);

  kwhServo.attach(2);  // attaches the servo on pin 9 to the servo object
  PushWattButton();
  resetServo.attach(12);
  //PushResetButton();

  WiFi.mode(WIFI_STA);

  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("");
  Serial.println("STAIP address: ");
  Serial.println(WiFi.localIP());

  Serial.println("");

  camera_config_t config;
  SetConfig( config, PIXFORMAT_JPEG, FRAMESIZE_VGA );
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    delay(1000);
    ESP.restart();
  }
  AdjustCamera();
  PrintCameraSensors();

  NTP();
  for (int t = 5; t > 0; t--) {
    delay(1000);
    Serial.println("Wait " + String(t));
  }
  saveCapturedImage();
}

static int print_reg(char* p, sensor_t* s, uint16_t reg, uint32_t mask) {
  return sprintf(p, "\"0x%x\":%u,", reg, s->get_reg(s, reg, mask));
}

void AdjustCamera() {
  sensor_t* s = esp_camera_sensor_get();
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
  //s->set_wb_mode( s, 1 );
}

void PrintCameraSensors() {
  static char json_response[1024];

  sensor_t* s = esp_camera_sensor_get();
  char* p = json_response;
  *p++ = '{';

  if (s->id.PID == OV5640_PID || s->id.PID == OV3660_PID) {
    for (int reg = 0x3400; reg < 0x3406; reg += 2) {
      p += print_reg(p, s, reg, 0xFFF);  //12 bit
    }
    p += print_reg(p, s, 0x3406, 0xFF);

    p += print_reg(p, s, 0x3500, 0xFFFF0);  //16 bit
    p += print_reg(p, s, 0x3503, 0xFF);
    p += print_reg(p, s, 0x350a, 0x3FF);   //10 bit
    p += print_reg(p, s, 0x350c, 0xFFFF);  //16 bit

    for (int reg = 0x5480; reg <= 0x5490; reg++) {
      p += print_reg(p, s, reg, 0xFF);
    }

    for (int reg = 0x5380; reg <= 0x538b; reg++) {
      p += print_reg(p, s, reg, 0xFF);
    }

    for (int reg = 0x5580; reg < 0x558a; reg++) {
      p += print_reg(p, s, reg, 0xFF);
    }
    p += print_reg(p, s, 0x558a, 0x1FF);  //9 bit
  } else if (s->id.PID == OV2640_PID) {
    p += print_reg(p, s, 0xd3, 0xFF);
    p += print_reg(p, s, 0x111, 0xFF);
    p += print_reg(p, s, 0x132, 0xFF);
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
#if CONFIG_LED_ILLUMINATOR_ENABLED
  p += sprintf(p, ",\"led_intensity\":%u\n", led_duty);
#else
  p += sprintf(p, ",\"led_intensity\":%d\n", -1);
#endif
#if CONFIG_ESP_FACE_DETECT_ENABLED
  p += sprintf(p, ",\"face_detect\":%u\n", detection_enabled);
#if CONFIG_ESP_FACE_RECOGNITION_ENABLED
  p += sprintf(p, ",\"face_enroll\":%u,\n", is_enrolling);
  p += sprintf(p, "\"face_recognize\":%u\n", recognition_enabled);
#endif
#endif
  *p++ = '}';
  *p++ = 0;
  Serial.println(json_response);
}

void loopNormal() {
  // saveCapturedImage();
  // delay(1000 * 30);
  if (CheckLapse()) {
    saveCapturedImage();
    if( CheckReset() )
    {
      PushResetButton();
    }
  }
  delay(1000 * 30); //60->30秒に短縮
}

void NTP() {
  configTime(9 * 3600L, 0, "ntp.nict.jp", "time.google.com");
  struct tm timeInfo;       //tmオブジェクトのtimeInfoを用意
  getLocalTime(&timeInfo);  //tmオブジェクトのtimeInfoに現在時刻を入れ込む
  // 時間を文字列に変換
  char timeStr[20];
  timeStr[0] = '\0';
  strftime(timeStr, sizeof(timeStr), "%Y/%m/%d %H:%M:%S", &timeInfo);
  Serial.println(timeStr);  //時間をシリアルモニタへ出力
}

#define TAKE_MINUTE 30

bool CheckLapse() {
  static bool taken = false;
  struct tm timeInfo;       //tmオブジェクトのtimeInfoを用意
  getLocalTime(&timeInfo);  //tmオブジェクトのtimeInfoに現在時刻を入れ込む
  // 時間を文字列に変換
  char timeStr[20];
  timeStr[0] = '\0';
  strftime(timeStr, sizeof(timeStr), "%Y/%m/%d %H:%M:%S", &timeInfo);
  Serial.println(timeStr);  //時間をシリアルモニタへ出力
  if ((timeInfo.tm_min % TAKE_MINUTE) == 0 && !taken) {
    Serial.println("Take photo");
    NTP();
    taken = true;
    return true;
  }
  if ((timeInfo.tm_min % TAKE_MINUTE) != 0) {
    taken = false;
  }
  Serial.println("NO time");
  return false;
}

#define RESET_HOUR 6
bool CheckReset()
{
  static bool reset = false;
  struct tm timeInfo;       //tmオブジェクトのtimeInfoを用意
  getLocalTime(&timeInfo);  //tmオブジェクトのtimeInfoに現在時刻を入れ込む
  // 時間を文字列に変換
  char timeStr[20];
  timeStr[0] = '\0';
  strftime(timeStr, sizeof(timeStr), "%Y/%m/%d %H:%M:%S", &timeInfo);
  Serial.println(timeStr);  //時間をシリアルモニタへ出力
  if( (timeInfo.tm_hour % RESET_HOUR) == 0 && !reset )
  {
    Serial.println("Reset KWh");
    reset = true;
    return true;
  }
  if( (timeInfo.tm_hour % RESET_HOUR) != 0 )
  {
    reset = false;
  }
  Serial.println("NO reset time");
  return false;
}

void saveCapturedImage() {
  PushWattButton();
  Serial.println("Connect to " + String(myDomain));
  WiFiClientSecure client;

  client.setInsecure();
  if (client.connect(myDomain, 443)) {
    Serial.println("Connection successful");
    camera_fb_t* fb = NULL;
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      delay(1000);
      ESP.restart();
      return;
    }
    esp_camera_fb_return(fb);
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      delay(1000);
      ESP.restart();
      return;
    }


    char* input = (char*)fb->buf;
    char output[base64_enc_len(3)];
    String imageFile = "";
    for (int i = 0; i < fb->len; i++) {
      base64_encode(output, (input++), 3);
      if (i % 3 == 0) imageFile += urlencode(String(output));
    }
    String Data = myFilename + mimeType + myImage;

    memset(fb->buf, 0, fb->len);  // メモリをゼロクリア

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
        // 応答がない場合はwaitingTimeを増やす必要があるかもしれない
        break;
      }
    }
    Serial.println();
    while (client.available()) {
      Serial.print(char(client.read()));
    }
  } else {
    Serial.println("Connected to " + String(myDomain) + " failed.");
    ESP.restart();
  }
  client.stop();
}

//https://github.com/zenmanenergy/ESP8266-Arduino-Examples/
String urlencode(String str) {
  String encodedString = "";
  char c;
  char code0;
  char code1;
  char code2;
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
      code2 = '\0';
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
      //encodedString+=code2;
    }
    yield();
  }
  return encodedString;
}