#include <BME280I2C.h>
#include <Wire.h>

/*
CLK=22
SDA=21
*/
class BME280Driver
{
private:
  BME280I2C bme;
  bool noSensor;

public:
  bool setup()
  {
    noSensor = true;
    Wire.begin();
    BME280I2C::Settings st = bme.getSettings();
    st.filter = BME280I2C::Filter::Filter_16;
    bme.setSettings((const BME280I2C::Settings&) st);
    int count = 3;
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
      noSensor = false;
      return true;
    case BME280::ChipModel_BMP280:
      Serial.println("Found BMP280 sensor! No Humidity available.");
      noSensor = false;
      return true;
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
  bool NoSensor()
  {
    return noSensor;
  }
};
