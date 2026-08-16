#include <Arduino.h>
#include <Keypad.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================================
// ANTI-THEFT LOCKER SYSTEM
// Arduino UNO + 4x4 Keypad + Servo + LCD + LEDs + Buzzer
// =====================================================

// ---------------- PIN DEFINITIONS ----------------

#define SERVO_PIN 10
#define BUZZER_PIN 11
#define GREEN_LED 12
#define RED_LED 13

// ---------------- KEYPAD ----------------

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};

Keypad keypad = Keypad(
    makeKeymap(keys),
    rowPins,
    colPins,
    ROWS,
    COLS
);

// ---------------- LCD ----------------

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- SERVO ----------------

Servo lockServo;

// ---------------- SECURITY ----------------

const char correctPassword[] = "1234";

const byte PASSWORD_LENGTH = 4;
const byte MAX_ATTEMPTS = 3;

const int LOCK_ANGLE = 0;
const int UNLOCK_ANGLE = 90;

const unsigned long UNLOCK_TIME = 5000;
const unsigned long LOCKOUT_TIME = 10000;

// ---------------- VARIABLES ----------------

char enteredPassword[PASSWORD_LENGTH + 1];

byte passwordIndex = 0;
byte failedAttempts = 0;

unsigned long unlockStartTime = 0;
unsigned long lockoutStartTime = 0;

// ---------------- STATES ----------------

enum SystemState
{
    LOCKED,
    UNLOCKED,
    LOCKOUT
};

SystemState currentState = LOCKED;

// =====================================================
// LCD FUNCTIONS
// =====================================================

void showLockedScreen()
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Locker Locked");

    lcd.setCursor(0, 1);
    lcd.print("Enter Password");
}

void showEnterPassword()
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Enter Password");

    lcd.setCursor(0, 1);
}

void showAccessGranted()
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Access Granted");

    lcd.setCursor(0, 1);
    lcd.print("Locker Open");
}

void showAccessDenied()
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Access Denied");

    lcd.setCursor(0, 1);
    lcd.print("Wrong Password");
}

void showTooManyAttempts()
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Too Many");

    lcd.setCursor(0, 1);
    lcd.print("Attempts!");
}

// =====================================================
// LED FUNCTIONS
// =====================================================

void greenLEDOn()
{
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
}

void redLEDOn()
{
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
}

void LEDsOff()
{
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, LOW);
}

// =====================================================
// PASSWORD FUNCTIONS
// =====================================================

void clearPassword()
{
    passwordIndex = 0;

    for (byte i = 0; i <= PASSWORD_LENGTH; i++)
    {
        enteredPassword[i] = '\0';
    }

    showEnterPassword();
}

bool checkPassword()
{
    enteredPassword[passwordIndex] = '\0';

    return strcmp(enteredPassword, correctPassword) == 0;
}

// =====================================================
// LOCK FUNCTIONS
// =====================================================

void lockLocker()
{
    lockServo.write(LOCK_ANGLE);

    currentState = LOCKED;

    LEDsOff();

    clearPassword();

    Serial.println("Locker LOCKED");
}

void unlockLocker()
{
    lockServo.write(UNLOCK_ANGLE);

    currentState = UNLOCKED;

    greenLEDOn();

    unlockStartTime = millis();

    showAccessGranted();

    Serial.println("ACCESS GRANTED");
    Serial.println("Locker UNLOCKED");
}

// =====================================================
// BUZZER
// =====================================================

void wrongPasswordBeep()
{
    tone(BUZZER_PIN, 1000);
    delay(300);
    noTone(BUZZER_PIN);
}

void alarm()
{
    Serial.println("ALARM ACTIVATED");

    for (byte i = 0; i < 5; i++)
    {
        tone(BUZZER_PIN, 1500);
        delay(300);

        noTone(BUZZER_PIN);
        delay(200);
    }
}

// =====================================================
// PASSWORD VERIFICATION
// =====================================================

void verifyPassword()
{
    if (passwordIndex == 0)
    {
        return;
    }

    if (checkPassword())
    {
        failedAttempts = 0;

        Serial.println("Correct Password");

        unlockLocker();
    }
    else
    {
        failedAttempts++;

        Serial.print("Wrong Password. Attempt: ");
        Serial.println(failedAttempts);

        redLEDOn();

        showAccessDenied();

        wrongPasswordBeep();

        delay(1000);

        if (failedAttempts >= MAX_ATTEMPTS)
        {
            currentState = LOCKOUT;

            showTooManyAttempts();

            redLEDOn();

            alarm();

            lockoutStartTime = millis();

            Serial.println("SYSTEM LOCKED OUT");
        }
        else
        {
            clearPassword();
        }
    }
}

// =====================================================
// KEYPAD
// =====================================================

void handleKey(char key)
{
    // CLEAR
    if (key == '*')
    {
        Serial.println("Password Cleared");

        clearPassword();

        return;
    }

    // ENTER
    if (key == '#')
    {
        verifyPassword();

        return;
    }

    // NUMBER
    if (passwordIndex < PASSWORD_LENGTH)
    {
        enteredPassword[passwordIndex] = key;

        passwordIndex++;

        lcd.setCursor(passwordIndex - 1, 1);
        lcd.print("*");

        Serial.print("*");
    }
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(9600);

    pinMode(GREEN_LED, OUTPUT);
    pinMode(RED_LED, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    lockServo.attach(SERVO_PIN);

    lcd.init();
    lcd.backlight();

    lockServo.write(LOCK_ANGLE);

    LEDsOff();

    showLockedScreen();

    Serial.println("==============================");
    Serial.println("ANTI-THEFT LOCKER SYSTEM");
    Serial.println("==============================");
    Serial.println("System Ready");
    Serial.println("Password: 1234");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    // ---------------- LOCKOUT ----------------

    if (currentState == LOCKOUT)
    {
        lockServo.write(LOCK_ANGLE);

        if (millis() - lockoutStartTime >= LOCKOUT_TIME)
        {
            failedAttempts = 0;

            currentState = LOCKED;

            LEDsOff();

            showLockedScreen();

            Serial.println("Lockout Finished");
            Serial.println("System Ready");
        }

        return;
    }

    // ---------------- UNLOCKED ----------------

    if (currentState == UNLOCKED)
    {
        if (millis() - unlockStartTime >= UNLOCK_TIME)
        {
            Serial.println("Auto Lock Activated");

            lockLocker();
        }

        return;
    }

    // ---------------- LOCKED ----------------

    if (currentState == LOCKED)
    {
        char key = keypad.getKey();

        if (key)
        {
            Serial.print("Key: ");
            Serial.println(key);

            handleKey(key);
        }
    }
}