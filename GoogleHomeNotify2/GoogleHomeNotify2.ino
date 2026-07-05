/*
ボード選択：ESP32 PICO-D4
Arduino IDE: Ver1.8.19(Windows Store 1.8.57.0))
Debug Level: Verbose

【重要】ESP32ボードパッケージはバージョン2.0.x系を使うこと（例:2.0.11）。
esp8266-google-home-notifierライブラリが内部で MDNS.IP(idx) を呼んでいるが、
このメソッドはESP32コア3.x系のESPmDNSライブラリで MDNS.address(idx) に改名されており、
3.x系のままだと以下のコンパイルエラーになる。
  error: 'class MDNSResponder' has no member named 'IP'
Arduino IDEの「ツール→ボード→ボードマネージャー」で「esp32 by Espressif Systems」を
2.0.x系に切り替えてからコンパイルすること。
*/

#include <WiFi.h>
#include <esp8266-google-home-notifier.h>

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char *startMessage3D = "3Dプリンタの監視を始めます";
const char *finishMessage3D = "3Dプリンタの印刷が終わりました";
const char *finishMessageElapse3D = "すでに3Dプリンタの印刷が終了しています";
const char *startMessageCNC = "CNCの監視を始めます";
const char *finishMessageCNC = "CNCの切削が終わりました";
const char *finishMessageElapseCNC = "すでにCNCの切削が終了しています";

#define ECHO 12  // Echo Pin
#define TRIG 13  // Trigger Pin
#define BEEP_PIN 14
#define PUSH_PIN 15
#define MEAS_COUNT 20  // 1 cycleの測定数

void Buzzer(int onOffMs[]) {
  int i = 0;
  while (onOffMs[i] != 0) {
    if (onOffMs[i] > 0) {
      digitalWrite(BEEP_PIN, HIGH);
      delay(onOffMs[i]);
    } else {
      digitalWrite(BEEP_PIN, LOW);
      delay(-onOffMs[i]);
    }
    i++;
  }
  digitalWrite(BEEP_PIN, LOW);
}

double MeasureDistance() {
  int measCnt = 0;
  double dista = 0;
  double Distance = 0;
  double Duration = 0;  //受信した間隔

  for (int i = 0; i < MEAS_COUNT; i++) {
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG, HIGH);  //超音波を出力
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);

    Duration = pulseIn(ECHO, HIGH);  //センサからの入力

    if (Duration > 0) {
      //dista = (Duration / 2) * 340 * 100 / 1000000;
      Distance += ((Duration / 2) * 340 * 100 / 1000000);  // 音速を340m/sで固定。気温補正なし
      measCnt += 1;
    }
    delay(50);
  }
  //return dista;
  return (double)(Distance / measCnt);  // defineで定義した回数分測定し、有効な値(> 0)を得た時の平均値を返す
}

#define SS 100
#define S 200
#define L 600
int buzzerSOS[] = { S, -S, S, -S, S, -S, L, -S, L, -S, L, -S, S, -S, S, -S, S, -S, 0 };
int buzzerOK1[] = { SS, -SS, SS, 0 };
int buzzerOK2[] = { SS, -SS, SS, 0 };

const char *startMessage = startMessage3D;
const char *finishMessage = finishMessage3D;
const char *finishMessageElapse = finishMessageElapse3D;

bool CNCmode = false;


bool Talk(const char *mes, int breathMs, int times) {
  GoogleHomeNotifier ghn;

  const char displayName[] = "リビング";

  Serial.println("connecting to Google Home...");
  if (ghn.device(displayName, "ja") != true) {
    Serial.println(ghn.getLastError());
    return false;
  }

  Serial.print("found Google Home(");
  Serial.print(ghn.getIPAddress());
  Serial.print(":");
  Serial.print(ghn.getPort());
  Serial.println(")");

  for (int tt = 0; tt < times; tt++) {
    if (ghn.notify(mes) != true) {
      Serial.println(ghn.getLastError());
      return false;
    }
    delay(breathMs);
  }

  Serial.println("Done.");

  return true;
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("");
  pinMode(ECHO, INPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(BEEP_PIN, OUTPUT);
  pinMode(PUSH_PIN, INPUT_PULLUP);

  Serial.print("connecting to Wi-Fi");
  delay(100);
  WiFi.mode(WIFI_STA);
  delay(100);
  WiFi.begin(ssid, password);
  delay(100);

  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());  //Print the local IP

  if (digitalRead(PUSH_PIN) == LOW) {
    CNCmode = true;
    startMessage = startMessageCNC;
    finishMessage = finishMessageCNC;
    finishMessageElapse = finishMessageElapseCNC;
    Serial.println("CNC mode");
  } else {
    Serial.println("3D printer mode");
  }

  if (Talk(startMessage, 0, 1)) {
    Buzzer(buzzerOK1);
  } else {
    Buzzer(buzzerSOS);
    ESP.restart();
  }
}

RTC_DATA_ATTR bool finishDone = false;
RTC_DATA_ATTR int finishDoneElapse = 0;
RTC_DATA_ATTR int fetch = 0;

void loop() {
  double dist = MeasureDistance();
  Serial.print("dist=");
  Serial.println(dist);
  bool pushed = CNCmode ? digitalRead(PUSH_PIN) == HIGH : false;
  Serial.println(pushed ? "pushed" : "No push");

  if (!finishDone) {
    if ((dist < 10 || pushed) && !finishDone) {
      Serial.println("feching...");
      if (++fetch == 3) {
        Serial.println("feched");
        finishDone = true;
        Talk(finishMessage, 5000, 3);
      }
    } else {
      Serial.println("canceld fech");
      fetch = 0;
    }
  } else {
    finishDoneElapse++;
    if (finishDoneElapse > 6 * 5)  //5分
    {
      Serial.println("Repeat notify");
      finishDoneElapse = 0;
      Talk(finishMessageElapse, 5000, 1);
    }
  }

  delay(1000 * 10);
  //DeepSleep::StartDeepSleepSec(10);
}
