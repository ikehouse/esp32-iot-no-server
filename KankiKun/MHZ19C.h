/*
CO2 Sensor Modile
MH-Z19C
UART接続
2つ目のハードウェアシリアルSerial2を使う
ESP32側のピンは
pin16:RX2
pin17:TX2
*/

#if true
#define DPRINT(x)   Serial.print(x)
#define DPRINT2(x,y)   Serial.print(x,y)
#define DPRINTLN(x) Serial.println(x)
#define DPRINTLN2(x,y) Serial.println(x,y)
#else
#define DPRINT(x)   
#define DPRINT2(x,y)
#define DPRINTLN(x) 
#define DPRINTLN2(x,y)
#endif

class HMZ19C
{
private:
 
    class CmdValue
    {
    public:
        unsigned char buf[9];
        void PrintBuf()
        {
            for( int i = 0; i < 9; i++ )
            {
                Serial.print(buf[i],HEX);
                Serial.print("-");
            }
            Serial.println();
        }
        unsigned char CalcChecksum()
        {
            unsigned char sum = 0;
            for( int i = 1; i < 8; i++ )
            {
                sum += buf[i];
            }
            DPRINT("Add byte:");
            DPRINTLN2(sum,HEX);
            sum = 0xff - sum;
            DPRINT("Negative:");
            DPRINTLN2(sum,HEX);
            sum += 0x01;
            DPRINT("Then+1:");
            DPRINTLN2(sum,HEX);
            return sum;
        }
        bool IsCheckOK()
        {
            return buf[8] == CalcChecksum();
        }
        void SetSelfCalibration(HardwareSerial &uart, bool on)
        {
            buf[0] = 0xff;
            buf[1] = 0x01;
            buf[2] = 0x79;
            buf[3] = on ? 0xA0 : 0x00;
            buf[4] = buf[5] = buf[6] = buf[7] = 0x00;
            buf[8] = CalcChecksum();
            PrintBuf();
            uart.write( buf, sizeof(buf) );
            uart.flush();
        }
        void SendCO2(HardwareSerial &uart)
        {
            buf[0] = 0xff;
            buf[1] = 0x01;
            buf[2] = 0x86;
            buf[3] = buf[4] = buf[5] = buf[6] = buf[7] = 0x00;
            buf[8] = CalcChecksum();
            PrintBuf();
            uart.write( buf, sizeof(buf) );
            uart.flush();
        }
        bool RecieveCO2(HardwareSerial &uart, int &co2, int& temp)
        {
            int cnt = 0;
            while( !uart.available() )
            {
                delay(100);
                if( cnt++ > 10 )
                {
                    DPRINTLN("cnt++ > 10");
                    return false;
                }
            }
            if( uart.read( buf, sizeof(buf) ) != sizeof(buf) )
            {
                DPRINTLN("ERR uart.read");
                return false;
            }
            PrintBuf();
            if( buf[0] != 0xff || buf[1] != 0x86 )
            {
                DPRINTLN("ERR buf[0] != 0xff || buf[1] != 0x86");
                return false;
            }
            co2 = (unsigned int)buf[2] * 256 + (unsigned int)buf[3];
            temp = (int)buf[4] - 40;
            return true;
        }
    };

public:
    bool setup()
    {
        Serial2.begin(9600);
        delay(100);
        CmdValue cmd;
        cmd.SetSelfCalibration(Serial2, true);
        return true;
    }
    bool Read(int& co2, int& temp)
    {
        CmdValue cmd;
        DPRINTLN("Read CO2...");
        cmd.SendCO2(Serial2);
        DPRINT("Wait CO2... ");
        if( !cmd.RecieveCO2(Serial2, co2, temp) )
        {
            DPRINTLN("NG");
            return false;
        }
        else
        {
            DPRINTLN(String("OK ")+co2+"ppm, "+temp+"℃");
            return true;
        }
    }
};
