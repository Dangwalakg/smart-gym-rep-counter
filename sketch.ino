#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <MPU6050.h>

// LCD + MPU6050
LiquidCrystal_I2C lcd(0x27, 16, 2);
MPU6050 mpu;

// Pins
#define TRIG_PIN 9
#define ECHO_PIN 8
#define MODE_BUTTON 7
#define BUZZER 6
#define POT_PIN A0

// Variables
int mode = 0; // 0-Endurance, 1-Strength, 2-Custom
int repCount = 0;
int setCount = 0;
int weight = 0;
float calories = 0;

unsigned long lastRepTime = 0;
unsigned long restStart = 0;
bool resting = false;

float distance;
float pitch, roll;

// Rep detection
bool inRep = false;
float prevDistance = 100;

// Mode names
String modes[] = {"Endurance", "Strength", "Custom"};

void setup() {
  Wire.begin();
  lcd.init();
  lcd.backlight();
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(MODE_BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  mpu.initialize();

  lcd.setCursor(0,0);
  lcd.print("Smart Gym v2.0");
  lcd.setCursor(0,1);
  lcd.print("Initializing...");
  delay(1500);
  lcd.clear();
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  float duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return prevDistance;
  distance = duration * 0.034 / 2;
  prevDistance = distance;
  return distance;
}

void getPostureAngles() {
  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  pitch = atan(ax / sqrt(pow(ay,2) + pow(az,2))) * (180.0 / 3.14);
  roll  = atan(ay / sqrt(pow(ax,2) + pow(az,2))) * (180.0 / 3.14);
}

void loop() {
  // Mode button
  if (digitalRead(MODE_BUTTON) == LOW) {
    mode = (mode + 1) % 3;
    tone(BUZZER, 800, 100);
    delay(500);
  }

  // Weight input
  weight = map(analogRead(POT_PIN), 0, 1023, 0, 100);

  // Distance detection for reps
  float dist = readDistance();

  if (dist < 15 && !inRep) {
    inRep = true;
    repCount++;
    tone(BUZZER, 1000, 70);
    lastRepTime = millis();
    if (repCount % 10 == 0) {
      setCount++;
      tone(BUZZER, 1200, 200);
    }

    // Calorie calculation
    float multiplier = (mode == 0) ? 0.12 : (mode == 1) ? 0.18 : 0.15;
    calories += (weight * 0.01) * multiplier;
  }
  if (dist > 20 && inRep) {
    inRep = false;
  }

  // Posture detection
  getPostureAngles();
  bool badPosture = (abs(pitch) > 30 || abs(roll) > 30); // adjust sensitivity
  if (badPosture) {
    tone(BUZZER, 600, 200);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("⚠ Bad Posture!");
    lcd.setCursor(0,1);
    lcd.print("Adjust Form...");
    delay(1000);
    lcd.clear();
  }

  // Auto rest timer
  if (millis() - lastRepTime > 7000 && !resting && repCount > 0) {
    resting = true;
    restStart = millis();
    tone(BUZZER, 500, 200);
  }
  if (resting) {
    unsigned long restTime = (millis() - restStart) / 1000;
    lcd.setCursor(0,0);
    lcd.print("Rest: ");
    lcd.print(restTime);
    lcd.print("s    ");
    if (restTime >= 10) {
      resting = false;
    }
  } else {
    lcd.setCursor(0,0);
    lcd.print("M:" + modes[mode] + " ");
    lcd.setCursor(0,1);
    lcd.print("R:");
    lcd.print(repCount);
    lcd.print(" S:");
    lcd.print(setCount);
    lcd.print(" Cal:");
    lcd.print(calories,1);
  }

  delay(200);
}