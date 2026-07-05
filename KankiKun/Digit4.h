/*
https://github.com/avishorp/TM1637
*/
#include "TM1637Display.h"

#define DIO 26
#define CLK 27
TM1637Display tm1637(CLK, DIO);

class Digit4
{
private:
    float nowCO2;
    float nowTemp;
    float nowHumi;
    float nowPress;
    int dispIndex;
    int dispSwLoop;
public:
    void setup()
    {
        Serial.println("Digit4.setup");
        tm1637.setBrightness(3);    //0-7
        dispIndex = 0;
        dispSwLoop = 0;
        nowCO2 = nowTemp = nowHumi = nowPress = 0;
    }
    void value(float co2, float temp, float humi, float press )
    {
        nowCO2 = co2;
        nowTemp = temp;
        nowHumi = humi;
        nowPress = press;
    }
    //1秒毎に呼び出すと表示を切り替える
    void tick()
    {
        Serial.println("Digit4.tick");

        if( --dispSwLoop <= 0 )
        {
            dispSwLoop = 5;//5秒毎に切り替える
            switch( dispIndex++ )
            {
                case 0:
                    showStr("CO2 ");
                    dispSwLoop = 1;
                    break;
                case 1:
                    showCO2(nowCO2);
                    break;
                case 2:
                    showStr("c   ");
                    dispSwLoop = 1;
                    break;
                case 3:
                    showTemp(nowTemp);
                    break;
                case 4:
                    showStr("P   ");
                    dispSwLoop = 1;
                    break;
                case 5:
                    showPress(nowPress);
                    break;
                case 6:
                    showStr("H   ");
                    dispSwLoop = 1;
                    break;
                case 7:
                    showHumi(nowHumi);
                    dispIndex = 0;
                    break;
            }
        }
    }
    uint8_t char2segments(char c)
    {
        switch (c)
        {
            case '0': return 0x3f;
            case '1': return 0x06;
            case '2': return 0x5b;
            case '3': return 0x4f;
            case '4': return 0x66;
            case '5': return 0x6d;
            case '6': return 0x7d;
            case '7': return 0x07;
            case '8': return 0x7f;
            case '9': return 0x6f;
            case '_' : return 0x08;
            case '^' : return 0x01; // ¯
            case '-' : return 0x40;
            case '*' : return 0x63; // °
            case ' ' : return 0x00; // space
            case 'A' : return 0x77;
            case 'B' : return 0x7c;
            case 'b' : return 0x7c;
            case 'c' : return 0x58;
            case 'C' : return 0x39;
            case 'D' : return 0x5e;
            case 'd' : return 0x5e;
            case 'E' : return 0x79;
            case 'e' : return 0x79;
            case 'F' : return 0x71;
            case 'f' : return 0x71;
            case 'h' : return 0x74;
            case 'H' : return 0x76;
            case 'I' : return 0x30;
            case 'J' : return 0x0e;
            case 'L' : return 0x38;
            case 'n' : return 0x54;
            case 'N' : return 0x37; // like ∩
            case 'O' : return 0x5c;
            case 'o' : return 0x5c;
            case 'P' : return 0x73;
            case 'q' : return 0x67;
            case 'u' : return 0x1c;
            case 'U' : return 0x3e;
            case 'y' : return 0x66; // =4
        }
        return 0;
    }
    void showStr(const char* str)
    {
        uint8_t seg[4];
        for(int i = 0; i < 4; i++ )
        {
            seg[i] = char2segments(str[i]);
        }
        tm1637.setSegments(seg);
    }
    void showPress(float w)
    {
        Serial.println("Digit4.showPress");
        tm1637.showNumberDec( w, false, 4, 0);
    }
    void showHumi(float w)
    {
        Serial.println("Digit4.showHumi");
        tm1637.showNumberDecEx( w*10, 0b00100000, false, 4, 0);
    }
    void showCO2(float w)
    {
        Serial.println("Digit4.showCO2");
        tm1637.showNumberDec( w, false, 4, 0);
    }
    void showTemp(float w)
    {
        Serial.println(String("Digit4.showTemp =")+w);
        tm1637.showNumberDecEx( w*10, 0b00100000, false, 4, 0);
    }
};
