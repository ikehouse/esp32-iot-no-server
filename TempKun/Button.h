#define PIN_BUTTON   0


class _Button
{
private:
    bool lastState;
    bool _lowOnMode;
public:
    void setup(bool lowOnMode = true)
    {
        _lowOnMode = lowOnMode;
        if( lowOnMode )
        {
    		pinMode(PIN_BUTTON, INPUT_PULLUP);
        }
        else
        {
    		pinMode(PIN_BUTTON, INPUT_PULLDOWN);
        }
        lastState = false;
    }
    bool IsPushing()
    {
        bool now = digitalRead(PIN_BUTTON) == (_lowOnMode ? LOW : HIGH);
        return now;
    }
    void Scan( bool& pushed )
    {
        bool now = digitalRead(PIN_BUTTON) == (_lowOnMode ? LOW : HIGH);
        pushed = !lastState && now;
        lastState = now;
    }
};

_Button Button;
