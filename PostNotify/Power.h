#define SSR_PIN 13

class _Power
{
public:
    void setup()
    {
      pinMode(SSR_PIN,OUTPUT);
    }
    void ON()
    {
      digitalWrite( SSR_PIN, HIGH );
    }
    void OFF()
    {
      digitalWrite( SSR_PIN, LOW );
    }
};

_Power  Power;