#include "DS3231.h"
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define TOUCHSENSORPIN 8
#define DS3231_ADDRESS 0x68

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define SCREEN_I2C_ADDRESS 0x3C
#define OLED_RESET_PIN -1

Adafruit_SSD1306 screen(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET_PIN);

DS3231 rtc;

unsigned long millisRunning;
bool auxTouch = false;
int touchState = 0;
int licPlate = 0;
const int EEPROM_ADDRESS = 0;
const byte interruptPin = 2;

String inputString = "";
bool stringComplete = false;

typedef struct {
  int day;
  int month;
  int year;
  int hour;
  int minute;
  int second;
  int dow;
} DateSL;

DateSL dateLocal;
String car = "          ";
String fullLicPlate = "       ";

void sleepMode();
void oledDisplay(int year, int month, int day, int dayOfWeek, int hour, int minute, int second, float temperature, int licPlate);
void processUartCommand(String command);
void EEPROM_wrtString(int addrOffset, const String &strToWrite);
String EEPROM_rdString(int addrOffSet);
void loadAll();

void setup() {
  Serial.begin(9600);

  pinMode(TOUCHSENSORPIN, INPUT);
  pinMode(interruptPin, INPUT);

  screen.begin(SSD1306_SWITCHCAPVCC, SCREEN_I2C_ADDRESS);

  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setTextColor(WHITE);
  screen.setCursor(0,0);
  screen.print("Initializing...");
  screen.display();
  delay(1000);
  screen.clearDisplay();
  screen.display();

  if (!rtc.begin()) {
    screen.setCursor(0,0);
    screen.print("RTC Error");
    screen.display();
    //Serial.println("Não foi possível encontrar o RTC. Verifique as conexões.");
    while (1) {

      delay(1000);
    }
  }
  screen.setCursor(0,0);
  screen.print("RTC Ok");
  screen.setCursor(0,16);
  screen.print("Loading data...");
  screen.display();
  delay(1000);  
  //Serial.println("RTC encontrado e funcionando corretamente!");

  loadAll();
  screen.clearDisplay();
  screen.display();

  attachInterrupt(digitalPinToInterrupt(interruptPin), digitalInterrupt, RISING);

  millisRunning = millis();
}


void loop() {
   while (Serial.available()) {
      char inChar = (char)Serial.read();

      if (inChar == '\n') {
         stringComplete = true;
      } else {
         inputString += inChar;
      }
    }

    if (stringComplete) {
      processUartCommand(inputString);
      inputString = "";
      stringComplete = false;
    }

   int year = rtc.getYear();
   int month = rtc.getMonth();
   int day = rtc.getDay();
   int dayOfWeek = rtc.getDayOfWeek();
   int hour = rtc.getHour();
   int minute = rtc.getMinute();
   int second = rtc.getSecond();
   float temperature = rtc.getTemperature();

   //showDisplayData(year, month, day, dayOfWeek, hour, minute, second, temperature, licPlate);
   //oledDisplay(year, month, day, dayOfWeek, hour, minute, second, temperature, licPlate);

//millisRunning = millis();

/*
   touchState = digitalRead(TOUCHSENSORPIN);
   if (touchState) {
     auxTouch = true;
     millisRunning = millis() + 5000;
     Serial.println("Sensor Tocado");
   }

   if (auxTouch) {
      if (millis() < millisRunning) {
        oledDisplay(year, month, day, dayOfWeek, hour, minute, second, temperature, licPlate);
      } else {
          screen.clearDisplay();
          screen.display();
          auxTouch = false;
      }
   }
   */
   
   oledDisplay(year, month, day, dayOfWeek, hour, minute, second, temperature, licPlate);
   
   if (millis() > millisRunning+10000) {
     millisRunning = millis();
     screen.clearDisplay();
     screen.display();
     sleepMode();
   }
   

   delay(1000);
} 

void digitalInterrupt() {

}

void sleepMode() {
  // Disable ADC
  ADCSRA &= ~(1<<7);
  // Enable Sleep
  SMCR |= (1<<2);   // Power down mode
  SMCR |= 1;        // Enable Sleep
  // Disable BOD
  MCUCR |= (3<<5);  // Set BODS and BODSE at the same time
  MCUCR = (MCUCR & ~(1<<5)) | (1<<6); // then set the BODS bit and clear the BODSE bit at the same time
  __asm__ __volatile__("sleep");
}

void oledDisplay(int year, int month, int day, int dayOfWeek, int hour, int minute, int second, float temperature, int licPlate) {
// screen.setTextColor(WHITE);
  screen.clearDisplay();

  screen.setCursor(0,0);
  if (day < 10)
    screen.print("0");
  screen.print(day);

  screen.print("/");

  if (month < 10)
    screen.print("0");
  screen.print(month);

  screen.print("/");
  screen.print(year - 2000);

  screen.setCursor(63,0);
  screen.print(rtc.getDowName(dayOfWeek));

   screen.setCursor(97,0);
   if (hour < 10)
      screen.print("0");
    screen.print(hour);
    screen.print(":");
    if (minute < 10)
       screen.print("0");
    screen.print(minute);

  screen.setCursor(0,12);
  screen.print(car);
  screen.setCursor(85, 12);
  screen.print(fullLicPlate.substring(0,3));
  screen.print("___");
  screen.print(fullLicPlate.substring(6));

  screen.display();
}

void processUartCommand(String command) {
  // Commands
  // car:<string>
  // day:<int>
  // month:<int>
  // year:<int>
  // dow:<int>
  // hour:<int>
  // minute:<int>
  // lic:<string>

  command.trim();
  command.toLowerCase();

  if (command.startsWith("car:")) {
    String newCar = command.substring(4);
    newCar.toUpperCase();
    Serial.println("Carro atualizado: " + newCar);
    car = newCar;
    return;
  }

  if (command.startsWith("day:")) {
    int newDay = command.substring(4).toInt();
    Serial.println("Dia atualizado: " + String(newDay));
    dateLocal.day = newDay;
    return;
  }

  if (command.startsWith("month:")) {
    int newMonth = command.substring(6).toInt();
    Serial.println("Mes atualizado: " + String(newMonth));
    dateLocal.month = newMonth;
    return;
  }

  if (command.startsWith("year:")) {
    int newYear = command.substring(5).toInt();
    Serial.println("Ano atualizado: " + String(newYear));
    dateLocal.year = newYear;
    return;
  }

  if (command.startsWith("dow:")) {
    int newDow = command.substring(4).toInt();
    //Serial.println("Dia da semana atualizado: " + String(newDow));
    Serial.println("Dia da semana atualizado: " + rtc.getDowName(newDow));
    dateLocal.dow = newDow;
    return;
  }

  if (command.startsWith("hour:")) {
    int newHour = command.substring(5).toInt();
    Serial.println("Hora atualizada: " + String(newHour));
    dateLocal.hour = newHour;
    return;
  }

  if (command.startsWith("minute:")) {
    int newMinute = command.substring(7).toInt();
    Serial.println("Minuto atualizado: " + String(newMinute));
    dateLocal.minute = newMinute;
    return;
  }
  
  if (command.startsWith("lic:")) {
    String newFullPlate = command.substring(4);
    int newLic = command.substring(10).toInt();
    newFullPlate.toUpperCase();
    Serial.println("Placa atualizada: " + newFullPlate);
    Serial.println("Final: " + newLic);
    licPlate = newLic;
    fullLicPlate = newFullPlate;
    return;
  }

  if (command.startsWith("rec:")) {
    Serial.println("RTC atualizado");
    // year, month, day, hour, minute, second
    rtc.setDateTime(dateLocal.year, dateLocal.month, dateLocal.day, dateLocal.dow, dateLocal.hour, dateLocal.minute, 00);
    EEPROM_wrtString(0, car);
    EEPROM_wrtString(11, fullLicPlate);
    EEPROM.read(19);

    return;
  }
  if (command.startsWith("clx:")) {
    Serial.println("Variaveis locais resetadas");
    dateLocal.day = 1;
    dateLocal.month = 1;
    dateLocal.year = 25;
    dateLocal.dow = 1;
    dateLocal.hour = 0;
    dateLocal.minute = 0;
    dateLocal.second = 0;
    licPlate = 0;
    car = "          ";
    fullLicPlate = "       ";
  }
}


void loadAll() {
  dateLocal.year = rtc.getYear();
  dateLocal.month = rtc.getMonth();
  dateLocal.day = rtc.getDay();
  dateLocal.dow = rtc.getDayOfWeek();
  dateLocal.hour = rtc.getHour();
  dateLocal.minute = rtc.getMinute();
  dateLocal.second = rtc.getSecond();
  
  car = EEPROM_rdString(0);
  fullLicPlate = EEPROM_rdString(11);
  licPlate = EEPROM.read(19);
}


void EEPROM_wrtString(int addrOffset, const String &strToWrite) {
  byte len = strToWrite.length();
  EEPROM.write(addrOffset, len);
  for (int i = 0; i < len; i++) {
    EEPROM.write(addrOffset + 1 + i, strToWrite[ i ]);
   }
}

String EEPROM_rdString(int addrOffSet) {
  int strLen = EEPROM.read(addrOffSet);
  char dados[strLen + 1];
  for (int i = 0; i < strLen; i++) {
    dados[ i ] = EEPROM.read(addrOffSet + 1 + i);
  }
  dados[strLen] = '\0';
  return String(dados);
}

