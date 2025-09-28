#ifndef DS3231_H
#define DS3231_H

#include <Arduino.h>
#include <Wire.h>

// Endereço I2C do DS3231
#define DS3231_ADDRESS 0x68

typedef struct {
  int day;
  int month;
  int year;
  int hour;
  int minute;
  int second;
  int dow;
  
 } DateS;
    
class DS3231 {
public:

  DS3231();

  bool begin();
  bool checkRTC();
  float getTemperature();
  String getDowName(int dayOfWeek);
  int getYear();
  int getMonth();
  int getDay();
  int getDayOfWeek();
  int getHour();
  int getMinute();
  int getSecond();
  DateS date;
  float temperature;

  void setDateTime(int year, int month, int day, int dayOfWeek, int hour, int minute, int second);
  bool checkRotation(int plate);

private:
  byte readRegister(byte reg);
  void writeRegister(byte reg, byte val);
  int bcdToDec(byte val);
  byte decToBcd(byte val);


};

#endif 
