#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int buttonPins[3] = {7, 6, 5};
const int ledPins[3] = {8, 9, 10};
int currents[3] = {0, 0, 0};
int battery[3] = {0, 0, 0};

unsigned long previousMillis[3] = {0, 0, 0};
const long interval = 10000; // 10 seconds per 1%

// LDR setup
const int ldrPin = A0;
const int lightLed = 12;
int threshold = 500;
int lightLevel = 0;

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.clear();

  for (int i = 0; i < 3; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    pinMode(ledPins[i], OUTPUT);
  }

  pinMode(lightLed, OUTPUT);
}

void loop() {
  String line = "";
  bool chargingFlags[3] = {false, false, false};
  unsigned long currentMillis = millis();

  // Read LDR value
  lightLevel = analogRead(ldrPin);
  bool ledOn = lightLevel < threshold;
  digitalWrite(lightLed, ledOn ? HIGH : LOW);

  // Handle charging ports
  for (int i = 0; i < 3; i++) {
    bool pressed = digitalRead(buttonPins[i]) == LOW;
    digitalWrite(ledPins[i], pressed ? HIGH : LOW);
    currents[i] = pressed ? 150 : 0;
    chargingFlags[i] = pressed;

    if (pressed) {
      if (currentMillis - previousMillis[i] >= interval) {
        previousMillis[i] = currentMillis;
        battery[i]++;
        if (battery[i] > 100) battery[i] = 100;
      }
    } else {
      battery[i] = 0;
      previousMillis[i] = currentMillis;
    }

    line += String(pressed ? "CHARGING" : "NOT CHARGING") + "," + String(currents[i]) + "," + String(battery[i]);
    if (i < 2) line += ";";
  }

  // Append LDR value for Python
  line += ";LDR:" + String(lightLevel);

  Serial.println(line);

  // LCD Display logic
  lcd.clear();
  if (chargingFlags[0] || chargingFlags[1] || chargingFlags[2]) {
    // Show first active charging port
    for (int i = 0; i < 3; i++) {
      if (chargingFlags[i]) {
        lcd.setCursor(0, 0);
        lcd.print("Port");
        lcd.print(i + 1);
        lcd.print(": ");
        lcd.print(battery[i]);
        lcd.print("%   ");

        lcd.setCursor(0, 1);
        lcd.print(currents[i]);
        lcd.print("mA Charging ");
        break;
      }
    }
  } else {
    // Show LDR and LED status if no charging
    lcd.setCursor(0, 0);
    lcd.print("Light:");
    lcd.print(lightLevel);
    lcd.print("    ");

    lcd.setCursor(0, 1);
    lcd.print("LED:");
    lcd.print(ledOn ? "ON " : "OFF");
    lcd.print("       ");
  }

  delay(500);
}
