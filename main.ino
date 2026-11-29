// Install HX711 library: https://randomnerdtutorials.com/arduino-load-cell-hx711/
// Install Wire.h library
// Install LiquidCrystal I2C library
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include "HX711.h"

// Load cell pins
int loadDoutPin = A0;
int loadSckPin = A1;

// Load cell configuration
HX711 scale;
float calibrationFactor = 0.0; // Adjust as needed

// Button pins
int addBtnPin = 7;
int subtractBtnPin = 8;
int calibratePin = 9;

// Button values
int addBtnPressed = LOW;
int subtractBtnPressed = LOW;
int calibrateBtnPressed = LOW;

// Calibration Modes:
int calibrateMode = 0;
int calibrateLimit = 3;

// Feeder settings
int feedAmountSettingInterval = 50;
int feedAmount = 0;

int feedIntervalSettingInterval = 30;
int feedInterval = 0;

const unsigned long oneMinute = 60 * 1000;

int feedLimitSettingInterval = 50;
int feedLimit = 0;

unsigned long startTime = 0;
unsigned long currentTime = 0;
long weight = 0;
long dispenseWeight = 0;
bool dispensing = false;

// LED pins
int blueLed = 6;
int greenLed = 10;
int redLed = 11;

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Motor pins
int enA = 5;
int in1 = 3;
int in2 = 4;

int motorPower = 0.8;

void setup() {
    Serial.begin(57600);
    startTime = millis();

    // Load cell
    scale.begin(loadDoutPin, loadSckPin);
    scale.set_scale(calibrationFactor);
    scale.tare();

    // Buttons
    pinMode(addBtnPin, INPUT);
    pinMode(subtractBtnPin, INPUT);
    pinMode(calibratePin, INPUT);

    // RGB LED
    pinMode(redLed, OUTPUT);
    pinMode(greenLed, OUTPUT);
    pinMode(blueLed, OUTPUT);

    // LCD
    lcd.init();
    lcd.backlight();

    // Motor driver
    pinMode(enA, OUTPUT);
    pinMode(in1, OUTPUT);
    pinMode(in2, OUTPUT);

    // Default motor to OFF state
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
}

// Function for displaying text to LCD
void display(String line1, String line2 = "") {
    delay(100);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

// Function for controlling RGB LED
void light(int red, int green, int blue) {
    analogWrite(redLed, red);
    analogWrite(greenLed, green);
    analogWrite(blueLed, blue);
}

void loop() {
    // Measure load
    if (scale.is_ready()) {
        weight = scale.get_units(10);
        Serial.print("HX711 reading: ");
        Serial.println(weight);
    } else {
        Serial.println("HX711 not found.");
    }

    // Read buttons
    bool addBtn = digitalRead(addBtnPin);
    bool subtractBtn = digitalRead(subtractBtnPin);
    bool calibrateBtn = digitalRead(calibratePin);

    // Update calibration mode
    if (calibrateBtn && !calibrateBtnPressed) {
        calibrateMode++;
        if (calibrateMode > calibrateLimit) {
            calibrateMode = 0;
        }
    }

    // Adjust settings based on mode
    if (addBtn && !addBtnPressed) {
        if (calibrateMode == 1) feedAmount += feedAmountSettingInterval;
        else if (calibrateMode == 2) feedInterval += feedIntervalSettingInterval;
        else if (calibrateMode == 3) feedLimit += feedLimitSettingInterval;
    }

    if (subtractBtn && !subtractBtnPressed) {
        if (calibrateMode == 1) feedAmount -= feedAmountSettingInterval;
        else if (calibrateMode == 2) feedInterval -= feedIntervalSettingInterval;
        else if (calibrateMode == 3) feedLimit -= feedLimitSettingInterval;
    }

    // Prevent negative values
    feedAmount = max(0, feedAmount);
    feedInterval = max(0, feedInterval);
    feedLimit = max(0, feedLimit);

    // Update button state
    addBtnPressed = addBtn;
    subtractBtnPressed = subtractBtn;
    calibrateBtnPressed = calibrateBtn;

    // Update LED
    if (dispensing) {
        light(255, 0, 0);
    } else if (calibrateMode != 0) {
        light(255, 255, 0);
    } else {
        light(0, 255, 0);
    }

    // Write to LCD
    if (calibrateMode == 0) {
        display("Next Dispense:", String((currentTime - startTime) / oneMinute));
    } else if (calibrateMode == 1) {
        display("Feed Amount:", String(feedAmount));
    } else if (calibrateMode == 2) {
        display("Feed Interval:", String(feedInterval));
    } else if (calibrateMode == 3) {
        display("Feed Limit:", String(feedLimit));
    }

    // Control motor dispensing
    if (weight >= feedLimit || weight - dispenseWeight >= feedAmount) {
        startTime = currentTime;
        dispensing = false;
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
        analogWrite(enA, 0);
    } else if (currentTime - startTime >= oneMinute * feedInterval) {
        dispenseWeight = weight;
        dispensing = true;
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
        analogWrite(enA, motorPower * 255);
    }

    // Update time
    currentTime = millis();
    delay(20);
}