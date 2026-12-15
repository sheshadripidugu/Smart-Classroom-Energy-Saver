
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================
// PIN CONFIGURATION
// =====================================

#define DHTPIN 2
#define DHTTYPE DHT11

#define ENTRY_IR 3
#define EXIT_IR 4

#define LED1 5
#define LED2 6
#define LED3 7

#define FAN1 8
#define FAN2 9

#define LDR_PIN A0

// =====================================
// SENSOR AND OUTPUT LOGIC
// =====================================

#define IR_DETECTED LOW

#define RELAY_ON LOW
#define RELAY_OFF HIGH

// LDR calibration
// Low ADC = Bright
// High ADC = Dark

#define DARK_THRESHOLD 600
#define BRIGHT_THRESHOLD 700

// =====================================
// OBJECTS
// =====================================

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =====================================
// GLOBAL VARIABLES
// =====================================

int studentCount = 0;

int sequenceState = 0;
// 0 = Idle
// 1 = Entry sensor detected first
// 2 = Exit sensor detected first
// 3 = Wait until both sensors clear

unsigned long sequenceStartTime = 0;

const unsigned long TIMEOUT = 3000;

int lightValue = 0;
bool isBright = false;

float temperature = 0;
float humidity = 0;

unsigned long lastDHT = 0;
unsigned long lastLCD = 0;
unsigned long lastSerial = 0;

// =====================================
// STUDENT COUNTING
// =====================================

void countStudents() {

  bool entryDetected =
    (digitalRead(ENTRY_IR) == IR_DETECTED);

  bool exitDetected =
    (digitalRead(EXIT_IR) == IR_DETECTED);

  switch (sequenceState) {

    case 0:

      if (entryDetected && !exitDetected) {

        sequenceState = 1;
        sequenceStartTime = millis();

        Serial.println("Entry sensor detected first");
      }

      else if (exitDetected && !entryDetected) {

        sequenceState = 2;
        sequenceStartTime = millis();

        Serial.println("Exit sensor detected first");
      }

      break;

    case 1:

      if (exitDetected) {

        studentCount++;

        Serial.println("ENTRY CONFIRMED");
        printCount();

        sequenceState = 3;
      }

      break;

    case 2:

      if (entryDetected) {

        if (studentCount > 0) {
          studentCount--;
          Serial.println("EXIT CONFIRMED");
        }

        else {
          Serial.println("Count already ZERO");
        }

        printCount();

        sequenceState = 3;
      }

      break;

    case 3:

      if (!entryDetected && !exitDetected) {

        sequenceState = 0;

        Serial.println("Ready for next student");
      }

      break;
  }

  // Sequence timeout

  if ((sequenceState == 1 || sequenceState == 2) &&
      millis() - sequenceStartTime > TIMEOUT) {

    Serial.println("Sequence timeout - ignored");

    sequenceState = 3;
  }
}

void printCount() {

  Serial.print("STUDENT COUNT: ");
  Serial.println(studentCount);
}

// =====================================
// LDR READING
// =====================================

void readLightSensor() {

  lightValue = analogRead(LDR_PIN);

  // Hysteresis prevents rapid switching

  if (lightValue <= DARK_THRESHOLD) {
    isBright = true;
  }

  else if (lightValue >= BRIGHT_THRESHOLD) {
    isBright = false;
  }
}

// =====================================
// FAN CONTROL
// =====================================

void controlFans() {

  // Fan 1 ON when at least one student is present

  if (studentCount >= 1) {
    digitalWrite(FAN1, RELAY_ON);
  }

  else {
    digitalWrite(FAN1, RELAY_OFF);
  }

  // Fan 2 ON when more than 3 students are present

  if (studentCount > 3) {
    digitalWrite(FAN2, RELAY_ON);
  }

  else {
    digitalWrite(FAN2, RELAY_OFF);
  }
}

// =====================================
// LED CONTROL
// =====================================

void controlLEDs() {

  // No students: all LEDs OFF

  if (studentCount == 0) {

    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    digitalWrite(LED3, LOW);

    return;
  }

  // Bright classroom: all LEDs OFF

  if (isBright) {

    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    digitalWrite(LED3, LOW);
  }

  // Dark classroom

  else {

    // 1 to 3 students: one light ON

    if (studentCount <= 3) {

      digitalWrite(LED1, HIGH);
      digitalWrite(LED2, LOW);
      digitalWrite(LED3, LOW);
    }

    // More than 3 students: all lights ON

    else {

      digitalWrite(LED1, HIGH);
      digitalWrite(LED2, HIGH);
      digitalWrite(LED3, HIGH);
    }
  }
}

// =====================================
// DHT11 READING
// =====================================

void readDHT() {

  if (millis() - lastDHT >= 2000) {

    lastDHT = millis();

    float newHumidity = dht.readHumidity();
    float newTemperature = dht.readTemperature();

    if (!isnan(newHumidity) && !isnan(newTemperature)) {

      humidity = newHumidity;
      temperature = newTemperature;
    }
  }
}

// =====================================
// LCD DISPLAY
// =====================================

void updateLCD() {

  if (millis() - lastLCD >= 500) {

    lastLCD = millis();

    lcd.setCursor(0, 0);

    lcd.print("Students: ");
    lcd.print(studentCount);
    lcd.print("    ");

    lcd.setCursor(0, 1);

    lcd.print("T:");
    lcd.print(temperature, 1);

    lcd.print(" H:");
    lcd.print(humidity, 0);

    lcd.print("%   ");
  }
}

// =====================================
// SERIAL MONITOR
// =====================================

void printStatus() {

  if (millis() - lastSerial >= 1000) {

    lastSerial = millis();

    Serial.print("Students: ");
    Serial.print(studentCount);

    Serial.print(" | LDR: ");
    Serial.print(lightValue);

    Serial.print(" | Light: ");
    Serial.print(isBright ? "BRIGHT" : "DARK");

    Serial.print(" | Temperature: ");
    Serial.print(temperature);

    Serial.print(" | Humidity: ");
    Serial.println(humidity);
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(9600);

  pinMode(ENTRY_IR, INPUT);
  pinMode(EXIT_IR, INPUT);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  pinMode(FAN1, OUTPUT);
  pinMode(FAN2, OUTPUT);

  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);

  digitalWrite(FAN1, RELAY_OFF);
  digitalWrite(FAN2, RELAY_OFF);

  dht.begin();

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Smart Classroom");

  lcd.setCursor(0, 1);
  lcd.print("Energy Saver");

  delay(4000);

  lcd.clear();

  Serial.println("SMART CLASSROOM ENERGY SAVER");
  Serial.println("============================");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  countStudents();

  readLightSensor();

  readDHT();

  controlFans();

  controlLEDs();

  updateLCD();

  printStatus();
}
