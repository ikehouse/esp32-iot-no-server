const int ledPin = 19;


static volatile int current;
static volatile int onTick;
static volatile int offTick;
static hw_timer_t *timerLED = NULL; 
static void IRAM_ATTR onTimerLED()
{
    current = current + 1;
    if( current >= onTick )
    {
        current = offTick;
    }
    digitalWrite(ledPin, current >=0 ? HIGH : LOW);
}

class _LED
{
private:
    typedef enum _mode
    {
        mode_OFF,
        mode_ON,
        mode_FLASH,
        mode_HIT
    } MODE;
    MODE mode;
    bool changeMode(MODE m)
    {
        if( mode != m )
        {
            mode = m;
            return true;
        }
        return false;
    }
public:
    void setup()
    {
        pinMode(ledPin, OUTPUT);
        mode = mode_OFF;
        OFF();

        timerLED = timerBegin(1000000);
        timerAttachInterrupt(timerLED, &onTimerLED);
        timerAlarm(timerLED, 100000, true, 0);
    }
    void Turn(MODE m, int on, int off)
    {
        if( changeMode(m) )
        {
            onTick = on;
            offTick = off;
            current = 0;
        }
    }
    void OFF()
    {
        Turn(mode_OFF, 0, -1);
    }
    void ON()
    {
        Turn(mode_ON, 1, 0);
    }
    void Flash()
    {
        Turn(mode_FLASH, 1, -19);
    }
    void Hit()
    {
        Turn(mode_HIT, 1, -1);
    }
};

_LED LED;
