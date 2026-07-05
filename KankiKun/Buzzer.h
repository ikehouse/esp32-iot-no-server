#define A2 110
#define AS2 116
#define B2 123
#define C3 130
#define CS3 138
#define D3 146
#define DS3 155
#define E3 164
#define F3 174
#define FS3 184
#define G3 195
#define GS3 207
#define A3 220
#define AS3 233
#define B3 246
#define C4 261
#define CS4 277
#define D4 293
#define DS4 311
#define E4 329
#define F4 349
#define FS4 369
#define G4 391
#define GS4 415
#define A4 440
#define AS4 466
#define B4 493
#define C5 523
#define CS5 554
#define D5 587
#define DS5 622
#define E5 659
#define F5 698
#define FS5 739
#define G5 783
#define GS5 830
#define A5 880
#define SHORT_BEEP 50
#define LONG_BEEP 100
#define LONGLONG_BEEP 500

//MH-Z19CのSerial2でpin17を使うのでpin5に変更
#define BEEP_PIN 5 

class Buzzer
{
public:
  void setup()
  {
    pinMode(BEEP_PIN, OUTPUT);
  }

  void Beep(int ms)
  {
    digitalWrite(BEEP_PIN, HIGH);
    delay(ms);
    digitalWrite(BEEP_PIN, LOW);
  }

  void Beep(int Hz, int ms)
  {
    int t1 = 1000000 / Hz;
    int t2 = t1 / 2;
    int c = (ms * 1000) / t1;
    //Serial.println(t2);
    for (; c > 0; c--)
    {
      digitalWrite(BEEP_PIN, HIGH);
      delayMicroseconds((int)t2);
      digitalWrite(BEEP_PIN, LOW);
      delayMicroseconds((int)t2);
    }
  }

  void SHORT()
  {
    Beep(5);
  }

  void OK()
  {
    Beep(5);
    delay(100);
    Beep(5);
  }

  void OK2()
  {
    Beep(5);
    delay(100);
    Beep(5);
    delay(100);
    Beep(5);
  }

  void ERR()
  {
    Beep(500);
  }

  void LONG()
  {
    Beep(1000);
  }
};
