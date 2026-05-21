#include <Keypad.h>
#include <Arduino.h>
#include <Wire.h>
#include "LiquidCrystal_I2C.h"
#include <EEPROM.h>
#define BUZZER_PIN 12
#define YELLOW_PIN 10
#define RED_PIN 13
#define GREEN_PIN 11
int brightness = 0;
int fadeAmount = 5;
String adminPw = "9812";
bool adminMode = false;
bool waitingForAdmin = false;
unsigned long lastUpdate = 0;
void updateBreathing(bool active) {
    if (!active) {
        analogWrite(YELLOW_PIN, 0);
        return;
    }

    if (millis() - lastUpdate > 10) {
        lastUpdate = millis();

        brightness += fadeAmount;

        if (brightness <= 0 || brightness >= 255) {
            fadeAmount = -fadeAmount;
        }

        analogWrite(YELLOW_PIN, brightness);
    }
}
LiquidCrystal_I2C lcd(0x27, 16, 2);
const byte ROWS = 4;
const byte COLS = 4;
void savePassWord(String pw) {
    //length save
    EEPROM.update(0, pw.length());
    for (int i = 0; i < pw.length(); i++) {
        EEPROM.update(i+1, pw[i]);
    }
    EEPROM.update(pw.length() + 1, 0);
}
String loadPassWord() {
    int len = EEPROM.read(0);
    if (len < 1 || len > 20) {
        return "1234";
    }
    String pw = "";
    for (int i = 0; i < len; i++) {
        pw += char(EEPROM.read(i));
    }
    return pw;
}
char keys[ROWS][COLS] = {
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
String input = "";
String pw;
void updateLCD() {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("PIN: ");
    lcd.print(input);
}
void setup() {
    Serial.begin(9600);
    pw = loadPassWord();
    if (pw.length() == 0) {
        pw = "1234";
    }
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(YELLOW_PIN, OUTPUT);
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0,0);
    lcd.print("Enter PIN");
}
bool changeMode = false;
String newPw = "";
void loop() {
    char key = keypad.getKey();
    bool typing =
    (input.length() > 0) ||
    (newPw.length() > 0) ||
    waitingForAdmin;
    updateBreathing(typing);
    if (!key) return;
    digitalWrite(BUZZER_PIN, HIGH);
    delay(25);
    digitalWrite(BUZZER_PIN, LOW);
    // RESET
    if (key == '*') {
        input = "";
        newPw = "";
        changeMode = false;
        adminMode = false;
        waitingForAdmin = false;
        lcd.clear();
        lcd.print("Enter PIN");
        return;
    }
    // ENTER ADMIN MODE REQUEST
    if (key == 'A') {
        input = "";
        waitingForAdmin = true;
        lcd.clear();
        lcd.print("ADMIN PIN:");
        return;
    }
    // SUBMIT KEY
    if (key == '#') {
        lcd.clear();
        //ADMIN CHECK STEP
        if (waitingForAdmin) {
            if (input == adminPw) {
                adminMode = true;
                changeMode = true;
                lcd.print("ADMIN OK");
                delay(1000);
                lcd.clear();
                lcd.print("NEW PIN:");
            } else {
                lcd.print("WRONG ADMIN");
                delay(1500);
                lcd.clear();
                lcd.print("Enter PIN");
            }
            waitingForAdmin = false;
            input = "";
            return;
        }
        //CHANGE PASSWORD STEP
        if (changeMode && adminMode) {
            pw = newPw;
            savePassWord(pw);
            lcd.print("PIN UPDATED");
            delay(1500);
            changeMode = false;
            adminMode = false;
            newPw = "";
            lcd.clear();
            lcd.print("Enter PIN");
            return;
        }
        //NORMAL LOGIN
        if (input == pw) {
            lcd.print("ACCESS GRANTED");
            for (int i = 0; i < 3; i++) {
                digitalWrite(GREEN_PIN, HIGH);
                digitalWrite(BUZZER_PIN, HIGH);
                delay(100);
                digitalWrite(GREEN_PIN, LOW);
                digitalWrite(BUZZER_PIN, LOW);
                delay(100);
            }
        } else {
            lcd.print("ACCESS DENIED");
            digitalWrite(RED_PIN, HIGH);
            digitalWrite(BUZZER_PIN, HIGH);
            delay(500);
            digitalWrite(BUZZER_PIN, LOW);
            digitalWrite(RED_PIN, LOW);
        }
        delay(1500);
        input = "";
        lcd.clear();
        lcd.print("Enter PIN");
        return;
    }
    //DIGIT INPUT
    if (waitingForAdmin) {
        input += key;
        lcd.setCursor(0, 1);
        lcd.print(input);
        return;
    }
    if (changeMode && adminMode) {
        newPw += key;
        lcd.setCursor(0, 1);
        lcd.print(newPw);
        return;
    }
    // NORMAL INPUT
    input += key;
    lcd.setCursor(0, 1);
    lcd.print(input);
}