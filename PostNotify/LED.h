#define LED_PIN 12

class _LED
{
public:
    void setup()
    {
        pinMode(LED_PIN, OUTPUT);
    }
    void ON()
    {
      digitalWrite( LED_PIN, HIGH );
    }
    void OFF()
    {
      digitalWrite( LED_PIN, LOW );
    }
};

_LED    LED;
