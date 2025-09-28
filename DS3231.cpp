#include "DS3231.h"

DS3231::DS3231() {}

bool DS3231::begin() {
  Wire.begin();
  return checkRTC();
}

bool DS3231::checkRTC() {
  Wire.beginTransmission(DS3231_ADDRESS);
  byte error = Wire.endTransmission();
  
  if (error == 0) {
    byte ctrl = readRegister(0x0E);
    return true; 
  }
  
  return false; 
}

byte DS3231::readRegister(byte reg) {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(reg);
  Wire.endTransmission();
  
  Wire.requestFrom(DS3231_ADDRESS, 1);
  
  if (Wire.available()) {
    return Wire.read();
  }
  
  return 0;
}

void DS3231::writeRegister(byte reg, byte val) {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

int DS3231::bcdToDec(byte val) {
  return ((val/16 * 10) + (val % 16));
}

byte DS3231::decToBcd(byte val) {
  return ((val/10 * 16) + (val % 10));
}

float DS3231::getTemperature() {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x11); 
  Wire.endTransmission();
  Wire.requestFrom(DS3231_ADDRESS, 2); 
  
  if (Wire.available() >= 2) {
    int8_t msb = Wire.read();
    uint8_t lsb = Wire.read();
    float temp = msb + ((lsb >> 6) * 0.25);
    return temp;
  }
  
  return -999.0;
}

String DS3231::getDowName(int dayOfWeek) {
  switch (dayOfWeek) {
    case 1: return "Dom";
    case 2: return "Seg";
    case 3: return "Ter";
    case 4: return "Qua";
    case 5: return "Qui";
    case 6: return "Sex";
    case 7: return "Sab";
  }
}

void DS3231::setDateTime(int ano, int mes, int dia, int dow, int hora, int minuto, int segundo) {
  if (dia == 0) dia = 1;
  if (mes == 0) mes = 1;
  if (ano == 0) ano = 2025;

  byte ctrl = readRegister(0x0E);
  writeRegister(0x0E, ctrl | 0x80);
  
  byte seg = decToBcd(segundo);
  byte min = decToBcd(minuto);
  byte hr = decToBcd(hora);
  byte dw = decToBcd(dow);
  byte dy = decToBcd(dia);
  byte mt = decToBcd(mes);
  byte yr = decToBcd(ano - 2000);
  
  writeRegister(0x00, seg);
  writeRegister(0x01, min);
  writeRegister(0x02, hr);
  writeRegister(0x03, dw);
  writeRegister(0x04, dy);
  writeRegister(0x05, mt);
  writeRegister(0x06, yr);
  
  writeRegister(0x0E, ctrl & 0x7F);
  
  Serial.println("Verificando dados escritos:");
  Serial.print("Segundos: "); Serial.println(bcdToDec(readRegister(0x00) & 0x7F));
  Serial.print("Minutos: "); Serial.println(bcdToDec(readRegister(0x01) & 0x7F));
  Serial.print("Horas: "); Serial.println(bcdToDec(readRegister(0x02) & 0x3F));
  Serial.print("Dia: "); Serial.println(bcdToDec(readRegister(0x04) & 0x3F));
  Serial.print("Mês: "); Serial.println(bcdToDec(readRegister(0x05) & 0x1F));
  Serial.print("Ano: "); Serial.println(bcdToDec(readRegister(0x06)) + 2000);
}

int DS3231::getYear() {
  date.year = bcdToDec(readRegister(0x06)) + 2000;
  return date.year;
}

int DS3231::getMonth() {
  date.month = bcdToDec(readRegister(0x05) & 0x1F);
  return date.month;
}

int DS3231::getDay() {
  date.day = bcdToDec(readRegister(0x04) & 0x3F);
  return date.day;
}

int DS3231::getDayOfWeek() {
  date.dow = bcdToDec(readRegister(0x03) & 0x07);
  return date.dow;
}

int DS3231::getHour() {
  date.hour = bcdToDec(readRegister(0x02) & 0x3F);
  return date.hour;
}

int DS3231::getMinute() {
  date.minute = bcdToDec(readRegister(0x01) & 0x7F);
  return date.minute;
}

int DS3231::getSecond() {
  date.second = bcdToDec(readRegister(0x01) & 0x7F);
  return date.second;
}

bool DS3231::checkRotation(int plate) {
   int dow = 0;

   if (plate == 1 || plate == 2)      dow = 2;
   else if (plate == 3 || plate == 4) dow = 3;
   else if (plate == 5 || plate == 6) dow = 4;
   else if (plate == 7 || plate == 8) dow = 5;
   else                               dow = 6;

   if (dow == date.dow) return true;
  
   return false;
}

