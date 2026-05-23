#include <Keypad.h>
#include <Arduino.h>
#include <Wire.h>
#include "LiquidCrystal_I2C.h"
#include <EEPROM.h>

#define BUZZER_PIN 12
#define YELLOW_PIN 10
#define RED_PIN 13
#define GREEN_PIN 11

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- STATES ----------------
typedef enum {
    STATE_LOCKED,
    STATE_CHECK_ADMIN,
    STATE_ADMIN_NEW_PIN,
    STATE_UNLOCKED
} State;

State currentState = STATE_LOCKED;

// ---------------- DATA ----------------
String input = "";
String newPw = "";
String pw;
String adminPw = "9812";

// ---------------- KEYPAD ----------------
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ---------------- EEPROM ----------------
void savePassWord(String pw) {
    EEPROM.update(0, pw.length());
    for (int i = 0; i < pw.length(); i++) {
        EEPROM.update(i + 1, pw[i]);
    }
}

String loadPassWord() {
    int len = EEPROM.read(0);
    if (len < 1 || len > 20) return "1234";

    String pw = "";
    for (int i = 0; i < len; i++) {
        pw += char(EEPROM.read(i + 1));
    }
    return pw;
}

// ---------------- UI ----------------
void showLocked() {
    lcd.clear();
    lcd.print("Enter PIN");
}

void showAdmin() {
    lcd.clear();
    lcd.print("ADMIN PIN:");
}

void showNewPin() {
    lcd.clear();
    lcd.print("NEW PIN:");
}

// ---------------- SETUP ----------------
void setup() {
    Serial.begin(9600);

    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(YELLOW_PIN, OUTPUT);

    lcd.init();
    lcd.backlight();

    pw = loadPassWord();
    if (pw.length() == 0) pw = "1234";

    showLocked();
}
void setLED(bool red, bool green, bool yellow) {
    digitalWrite(YELLOW_PIN, yellow);
    digitalWrite(RED_PIN, red);
    digitalWrite(GREEN_PIN, green);
}
void loop() {
    char key = keypad.getKey();
    if (!key) return;

    // beep
    digitalWrite(BUZZER_PIN, HIGH);
    delay(25);
    digitalWrite(BUZZER_PIN, LOW);

    // GLOBAL RESET
    if (key == '*') {
        input = "";
        newPw = "";
        currentState = STATE_LOCKED;
        showLocked();
        return;
    }

    switch (currentState) {

        // ---------------- LOCKED ----------------
        case STATE_LOCKED:

            if (key == 'A') {
                currentState = STATE_CHECK_ADMIN;
                setLED(false, false, true);
                input = "";
                showAdmin();
                return;
            }

            if (key == '#') {
                lcd.clear();
                setLED(false, false, true);
                if (input == pw) {
                    setLED(false, true, false);
                    lcd.print("ACCESS GRANTED");
                    for (int i = 0; i < 3; i++) {
                        digitalWrite(GREEN_PIN, HIGH);
                        digitalWrite(BUZZER_PIN, HIGH);
                        delay(100);
                        digitalWrite(GREEN_PIN, LOW);
                        digitalWrite(BUZZER_PIN, LOW);
                        delay(100);
                    }
                    currentState = STATE_UNLOCKED;
                    input = "";
                    newPw = "";
                    lcd.clear();
                    lcd.print("UNLOCKED");
                    lcd.setCursor(0, 1);
                    lcd.print("Press # to lock");
                } else {
                    lcd.print("ACCESS DENIED");
                    digitalWrite(RED_PIN, HIGH);
                    digitalWrite(BUZZER_PIN, HIGH);
                    delay(500);
                    digitalWrite(BUZZER_PIN, LOW);
                    digitalWrite(RED_PIN, LOW);
                    delay(1000);
                    showLocked();
                }
                input = "";
                return;
            }
            input += key;
            lcd.setCursor(0, 1);
            lcd.print(input);
            return;

        // ---------------- ADMIN CHECK ----------------
        case STATE_CHECK_ADMIN:
            if (key == '#') {
                lcd.clear();
                if (input == adminPw) {
                    lcd.print("ADMIN OK");
                    delay(1000);

                    currentState = STATE_ADMIN_NEW_PIN;
                    newPw = "";
                    showNewPin();
                } else {
                    lcd.print("WRONG ADMIN");
                    delay(1500);

                    currentState = STATE_LOCKED;
                    showLocked();
                }

                input = "";
                return;
            }

            input += key;
            lcd.setCursor(0, 1);
            lcd.print(input);
            return;

        // ---------------- NEW PIN ----------------
        case STATE_ADMIN_NEW_PIN:

            if (key == '#') {
                pw = newPw;
                savePassWord(pw);

                lcd.clear();
                lcd.print("PIN UPDATED");

                delay(1500);

                currentState = STATE_LOCKED;
                showLocked();
                newPw = "";
                return;
            }

            newPw += key;
            lcd.setCursor(0, 1);
            lcd.print(newPw);
            return;

        // ---------------- UNLOCKED ----------------
        case STATE_UNLOCKED:

            static bool shown = false;

            if (!shown) {
                lcd.clear();
                lcd.print("UNLOCKED");
                lcd.setCursor(0, 1);
                lcd.print("Press # to lock");
                shown = true;
            }

            if (key == '#') {
                shown = false;
                currentState = STATE_LOCKED;
                input = "";
                showLocked();
                return;
            }

            return;
    }
}