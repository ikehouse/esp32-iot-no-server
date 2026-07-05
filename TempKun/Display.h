/*
CPU=40MHzでないと通信が不安定で表示が変になる
*/
#include "TM1637.h"

#define DIO 16
#define CLK 17
TM1637 tm1637(CLK, DIO);

class _Display
{
private:
    bool error;
    int brightTimer;
private:
    int displayWait;
    float nowTemp;
public:
    void setup()
    {
        error = false;
        tm1637.init();
        tm1637.set(BRIGHT_DARKEST); //BRIGHT_TYPICAL = 2,BRIGHT_DARKEST = 0,BRIGHTEST = 7;
        brightTimer = 0;
        displayWait = 0;
        tm1637.point(true);
    }
    void bright()
    {
        tm1637.set(BRIGHT_TYPICAL);
        brightTimer = 5;
    }
    void now(float w )
    {
        nowTemp = w;
    }
    void tick()
    {
        if( brightTimer > 0 && --brightTimer == 0 )
        {
            tm1637.set(BRIGHT_DARKEST);
        }
        temp(nowTemp);
    }
    void tempNum(float w)
    {
        tm1637.displayNum( w, 1 );
    }
    void temp(float w)
    {
        const int8_t OFF = 0x7E;
        const int8_t ERR = 0x0E;
        bool minus = false;
        if( w < 0 )
        {
            minus = true;
            w = -w;
        }
        int8_t dispData[4] = {OFF, OFF, OFF, minus ? (int8_t)'-' : OFF};
        if (error)
        {
            for (int i = 0; i < 4; i++)
            {
                dispData[i] = ERR;
            }
        }
        else
        {
            w *= 10;
            int value = w > 999 ? 999 : w;
            for (int i = 0; i < 3; i++)
            {
                dispData[2 - i] = value % 10;
                value /= 10;
            }
        }
        tm1637.display(dispData);
    }
    void setError(bool on )
    {
        error = on;
    }
};

_Display Display;
