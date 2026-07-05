const int beepPin=23;

class _Buzzer
{
public:
  void setup()
  {
    pinMode(beepPin, OUTPUT);
  }

  void Beep(int ms)
  {
    digitalWrite(beepPin, HIGH);
    delay(ms);
    digitalWrite(beepPin, LOW);
  }

  void Beep(int Hz, int ms)
  {
    int t1 = 1000000 / Hz;
    int t2 = t1 / 2;
    int c = (ms * 1000) / t1;
    //Serial.println(t2);
    for (; c > 0; c--)
    {
      digitalWrite(beepPin, HIGH);
      delayMicroseconds((int)t2);
      digitalWrite(beepPin, LOW);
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

  void ERR2()
  {
    Beep(200);
    delay(100);
    Beep(500);
  }

  void LONG()
  {
    Beep(1000);
  }

  void DIGIT(int n)
  {
    if (n >= 5)
    {
      n -= 5;
      Beep(300);
      delay(200);
    }
    for (int i = 0; i < n; i++)
    {
      Beep(100);
      delay(200);
    }
  }

  void FLOAT(float n)
  {
    int N = (int)(n * 1000.0);
    int I = (N + 5) / 10;
    int D = I / 100;
    DIGIT(D);
    delay(1000);

    I -= D * 100;
    D = I / 10;
    DIGIT(D);
    delay(1000);

    I -= D * 10;
    D = I / 1;
    DIGIT(D);
  }
};

_Buzzer Buzzer;