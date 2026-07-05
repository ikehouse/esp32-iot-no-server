#include <BME280I2C.h>
#include <Wire.h>

/*
SDA -> pin21
SCL -> pin22
*/

class _BME280Driver
{
private:
  BME280I2C bme;

public:
/*
I2Cアドレスの切り替えはSDOピンのHi/Lowで
http://cactus.io/hookups/sensors/barometric/bme280/hookup-arduino-to-bme280-barometric-pressure-sensor
*/
  bool setup(BME280I2C::I2CAddr i2cadr = BME280I2C::I2CAddr_0x76)
  {
    Wire.begin();
    BME280I2C::Settings st = bme.getSettings();
    st.filter = BME280::Filter::Filter_16;
    st.bme280Addr = i2cadr;
    bme.setSettings(st);
    int count = 10;
    while (!bme.begin())
    {
      Serial.println("Could not find BME280 sensor!");
      if (--count < 0)
      {
        return false;
      }
      delay(1000);
    }
    switch (bme.chipModel())
    {
    case BME280::ChipModel_BME280:
      Serial.println("Found BME280 sensor! Success.");
      return true;
    case BME280::ChipModel_BMP280:
      Serial.println("Found BMP280 sensor! No Humidity available.");
      return false;
    default:
      Serial.println("Found UNKNOWN sensor! Error!");
      return false;
    }
  }
  void Read(float &temp, float &hum, float &pres)
  {
    BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
    BME280::PresUnit presUnit(BME280::PresUnit_hPa);
    bme.read(pres, temp, hum, tempUnit, presUnit);
  }
  float Temp()
  {
    return bme.temp();
  }
  /// @brief 小数点１位までで切り捨て
  /// @return 
  float Temp2()
  {
    return (float)((int)(Temp() * 10))/10;
  }
  float Pres()
  {
    return bme.pres();
  }
};

_BME280Driver BME280;   //フリーザー用センサー
_BME280Driver BME280temperature;  //気温用センサー