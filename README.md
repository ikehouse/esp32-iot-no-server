# サーバー不要・Googleだけで完結するESP32 IoT

Kindle本「サーバー不要・Googleだけで完結するESP32 IoT」のサンプルコードです。

ESP32 → WiFi → Google Apps Script → Googleスプレッドシートというパイプラインで、サーバーなし・クラウド費用なしで自宅IoTを実現する方法を解説しています。

---

## 収録スケッチ

### 第2章チュートリアル

| フォルダ | 内容 | 対応章 |
|---|---|---|
| `Chapter2_SensorTest` | BME280センサー動作確認（WiFi不要） | 第2章 |
| `Chapter2_BasicPipeline` | BME280→WiFi→GAS→スプレッドシートの基本パイプライン | 第2章 |

### 実用スケッチ

| フォルダ | 内容 | 対応章 |
|---|---|---|
| `KankiKun` | 温湿度・CO2監視（複数拠点対応・Configモード付き） | 第2〜4章 |
| `TempKun` | フリーザー温度監視・異常時メール通知 | 第5章 |
| `PostNotify` | 郵便到着通知（押しボタン式・SSR自己保持回路） | 第6章 |
| `HumanRader2` | PIR人感センサー防犯・在宅モード切替 | 第7章 |
| `ESP32_CAM_TimeLapse` | 定点撮影・タイムラプス | 第8章 |
| `GoogleHomeNotify2` | 3Dプリンタ完了をGoogle Homeで通知 | 第9章 |
| `WattMeterReader` | ESP32-CAMで電力計を撮影しGASでOCR | 第10章 |

---

## 必要なライブラリ

### ボードパッケージ

Arduino IDEのボードマネージャーで以下をインストールしてください。

- **esp32 by Espressif Systems**：全スケッチ共通

### 外部ライブラリ（Library Managerからインストール）

| ライブラリ名 | 作者 | 使用スケッチ | 検索キーワード |
|---|---|---|---|
| BME280 | Tyler Glenn (finitespace) | Chapter2_SensorTest・Chapter2_BasicPipeline・KankiKun・TempKun | `BME280` |
| TM1637 | Avishay Orpaz | TempKun | `TM1637` |
| CircularBuffer | AgileWare | TempKun・PostNotify | `CircularBuffer` |
| ESP32Servo | Kevin Harrington | WattMeterReader | `ESP32Servo` |
| esp8266-google-home-notifier | Sarweshkumar C R | GoogleHomeNotify2 | `google home notifier` |

### プロジェクト内に同梱済み（別途インストール不要）

以下のライブラリはフォルダ内にソースコードごと含まれています。

- `TM1637Display`（KankiKun内）
- `Base64`（WattMeterReader内）
- `HTTPSRedirect`（HumanRader2内）
- `ESP32Ping`（TempKun・HumanRader2・PostNotify内）

---

## セットアップ方法

各スケッチをコンパイルする前に、WiFi認証情報とGASのデプロイURLを設定する必要があります。

### Configモード対応スケッチ（KankiKun・TempKun・HumanRader2・PostNotify）

これらのスケッチはコードを書き換えずにWiFiを設定できます。

1. ESP32に書き込む
2. 起動後のカウントダウン中にBOOTボタン（GPIO0）を押す
3. スマートフォンでスケッチ名のWiFiアクセスポイントに接続する
4. ブラウザで `http://192.168.222.1` を開いて設定画面から入力する

### 直接書き込みが必要なスケッチ

`Chapter2_BasicPipeline`・`GoogleHomeNotify2`・`ESP32_CAM_TimeLapse`・`WattMeterReader`は、コード内の以下の箇所を書き換えてから書き込んでください。

```cpp
const char* ssid     = "YOUR_WIFI_SSID";      // ← 自分のWiFiのSSID
const char* password = "YOUR_WIFI_PASSWORD";  // ← 自分のWiFiのパスワード
```

GASのデプロイURLが必要なスケッチは、本書の該当章を参照してください。

---

## 動作確認環境

- ESP32（各種開発ボード）
- Arduino IDE 2.x
- Google アカウント（GAS・スプレッドシート用）
