
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin connections
const int trigPin = 4;
const int echoPin = 5;
const int servoPin = 6;
const int irPin = 7;

const int greenPin = 8;
const int yellowPin = 9;
const int redPin = 10;
const int buzzerPin = 11;

// Settings
const int occupiedDistance = 10;  // Change after testing
const int closedAngle = 0;
const int openAngle = 90;

Servo gate;

bool gateOpen = false;
bool previousIR = HIGH;
bool buzzerOn = false;

unsigned long gateTimer = 0;
unsigned long buzzerTimer = 0;

// Measure ultrasonic distance
float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2;
}

// Display text on LCD
void printLine(int row, const char* message) {
  lcd.setCursor(0, row);
  lcd.print("                ");
  lcd.setCursor(0, row);
  lcd.print(message);
}

// Turn on the buzzer briefly
void beep() {
  digitalWrite(buzzerPin, HIGH);
  buzzerOn = true;
  buzzerTimer = millis();
}

void setup() {
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(irPin, INPUT);

  pinMode(greenPin, OUTPUT);
  pinMode(yellowPin, OUTPUT);
  pinMode(redPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  digitalWrite(buzzerPin, LOW);

  gate.attach(servoPin);
  gate.write(closedAngle);

  lcd.init();
  lcd.backlight();

  printLine(0, "SMART PARKING");
  printLine(1, "SYSTEM READY");
  delay(2000);
  lcd.clear();
}

void loop() {
  float distance = getDistance();
  int irValue = digitalRead(irPin);

  // Check whether the parking slot can be measured
  bool sensorValid = (distance >= 2 && distance <= 400);
  bool occupied = sensorValid && (distance <= occupiedDistance);
  bool slotFree = sensorValid && (distance > occupiedDistance);

  // IR sensor: LOW means vehicle detected
  bool vehicleDetected = (irValue == LOW && previousIR == HIGH);
  previousIR = irValue;

  // Vehicle arrives at entrance
  if (vehicleDetected) {
    if (slotFree) {
      gateOpen = true;
      gateTimer = millis();
      gate.write(openAngle);
      beep();

      Serial.println("Vehicle detected - Gate opening");
    }
    else if (occupied) {
      beep();
      Serial.println("Parking full");
    }
    else {
      beep();
      Serial.println("Ultrasonic sensor check required");
    }
  }

  // Turn buzzer off after a short beep
  if (buzzerOn && millis() - buzzerTimer >= 150) {
    digitalWrite(buzzerPin, LOW);
    buzzerOn = false;
  }

  // Close gate after 3 seconds
  if (gateOpen && millis() - gateTimer >= 3000) {
    gate.write(closedAngle);
    gateOpen = false;
    Serial.println("Gate closed");
  }

  // Traffic light and LCD status
  if (!sensorValid) {
    digitalWrite(redPin, HIGH);
    digitalWrite(yellowPin, LOW);
    digitalWrite(greenPin, LOW);

    printLine(0, "SENSOR ERROR");
    printLine(1, "CHECK SLOT");
  }
  else if (gateOpen) {
    digitalWrite(redPin, LOW);
    digitalWrite(yellowPin, HIGH);
    digitalWrite(greenPin, LOW);

    printLine(0, "VEHICLE DETECTED");
    printLine(1, "GATE OPEN");
  }
  else if (occupied) {
    digitalWrite(redPin, HIGH);
    digitalWrite(yellowPin, LOW);
    digitalWrite(greenPin, LOW);

    printLine(0, "PARKING FULL");
    printLine(1, "SLOT OCCUPIED");
  }
  else {
    digitalWrite(redPin, LOW);
    digitalWrite(yellowPin, LOW);
    digitalWrite(greenPin, HIGH);

    printLine(0, "SMART PARKING");
    printLine(1, "SLOT AVAILABLE");
  }

  Serial.print("IR: ");
  Serial.print(irValue);
  Serial.print(" | Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(100);
}
