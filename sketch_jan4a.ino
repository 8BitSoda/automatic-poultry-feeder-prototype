#include <LiquidCrystal.h>
LiquidCrystal lcd(7, 6, 10, 11, 12, 13);

const int sensorPin = A0;
const int offsetPin = A1;

void setup() {
  Serial.begin(9600);

  lcd.begin(16, 2);
}

void loop() {
  int offsetVal = analogRead(offsetPin);
  float offset = (offsetVal / 1024.0) * 100 - 50;

  int sensorVal = analogRead(sensorPin);
  float voltage = (sensorVal / 1024.0) * 5.0;
  float temperature = ((voltage - 0.5) * 100) + offset;

  Serial.println(offset);
  Serial.println("Temperature: " + String(temperature) + "C, Voltage: " + String(voltage));

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: " + String(temperature));
  lcd.setCursor(0, 1);

  if (temperature <= 0) {
    lcd.print("It's freezing!");
  } else if (temperature <= 10) {
    lcd.print("It's chilly..."); 
  } else if (temperature <= 30) {
    lcd.print("It's warm");
  } else if (temperature > 30) {
    lcd.print("It's hot!");
  }

  delay(200);
}
