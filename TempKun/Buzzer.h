#define BEEP_PIN 12

class _Buzzer
{
public:
    void test()
    {
        setup();
        Pi();
    }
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
    void Pi()
    {
        Beep(20);
    }
    void SHORT()
    {
        Beep(5);
    }
    void OK()
    {
        Beep(20);
        delay(100);
        Beep(20);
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
    void Error()
    {
        Beep(100);
        delay(500);
        Beep(1000);
    }
};

_Buzzer Buzzer;