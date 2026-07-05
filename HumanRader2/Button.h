const int buttonPin = 32;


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
    		pinMode(buttonPin, INPUT_PULLUP);
        }
        else
        {
    		pinMode(buttonPin, INPUT_PULLDOWN);
        }
        lastState = false;
    }
    bool IsPushing()
    {
        bool now = digitalRead(buttonPin) == (_lowOnMode ? LOW : HIGH);
        return now;
    }
    bool IsPushed()
    {
        bool now = digitalRead(buttonPin) == (_lowOnMode ? LOW : HIGH);
        bool pushed = !lastState && now;
        lastState = now;
        return pushed;
    }
    void PrintState()
    {
        Serial.println(digitalRead(buttonPin));
    }
};

_Button Button;
