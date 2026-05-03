#include <Arduino.h>
#include <LiquidCrystal.h>

// ---------------- Sensor Pins ----------------
const int TRIG_PIN = 2;
const int ECHO_PIN = 3;
const int THERMISTOR_PIN = A0;
const int LDR_PIN = A1;

// LCD pins (parallel, NOT I2C)
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 6, d7 = 7;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// ---------------- Motor Pins (L293D) ----------------
const int M2_EN = 8;     // Enable pin (H-bridge enable)
const int M2_speed = 9;  // IN3 (PWM)
const int M2_speed_c = 10;  // IN4 (PWM)

// ---------------- Setup ----------------
void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(M2_speed, OUTPUT);
  pinMode(M2_speed_c, OUTPUT);
  pinMode(M2_EN, OUTPUT);

  digitalWrite(M2_EN, LOW);    // motor off initially
  analogWrite(M2_speed, 0);
  analogWrite(M2_speed_c, 0);

  lcd.begin(16, 2);
  lcd.print("System Start...");
  delay(1000);
  lcd.clear();
}

// ---------------- Motor Function ----------------
void motor2(int dir, int pwm) {
  pwm = constrain(pwm, 0, 255);

  if (dir > 0) {     // CW
    digitalWrite(M2_EN, HIGH);
    analogWrite(M2_speed, pwm);
    analogWrite(M2_speed_c, 0);
  }
  else if (dir < 0) { // CCW
    digitalWrite(M2_EN, HIGH);
    analogWrite(M2_speed, 0);
    analogWrite(M2_speed_c, pwm);
  }
  else {              // STOP
    digitalWrite(M2_EN, LOW);
    analogWrite(M2_speed, 0);
    analogWrite(M2_speed_c, 0);
  }
}

// ---------------- Distance ----------------
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  return duration * 0.0343 / 2.0;
}

// ---------------- Temperature via NTC ----------------
float readTemp() {
  int adc = analogRead(THERMISTOR_PIN);

  if (adc <= 0 || adc >= 1023) return -1000;  // error

  float beta = 3950.0;
  float R0 = 10000.0;
  float T0 = 298.15;
  float Rs = 10000.0;
  float Vout = adc * (5.0 / 1023.0);

  float Rntc = Rs * (5.0 / Vout - 1.0);
  float tempK = 1.0 / ((1.0/T0) + (1.0/beta) * log(Rntc / R0));
  return tempK - 273.15;
}

// ---------------- Loop ----------------
void loop() {
  float temp = readTemp();
  float dist = readDistance();

  // Fan control logic
  int fanPWM = 0;

  if (dist > 0 && dist < 120) {  // human near
    if (temp < 15) fanPWM = 0;
    else if (temp < 30) fanPWM = 120;
    else fanPWM = 220;
  } else {
    fanPWM = 0;
  }

  motor2(1, fanPWM);

  // -------- LCD Display --------
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(temp, 1);
  lcd.print(" C     ");

  lcd.setCursor(0, 1);
  lcd.print("PWM: ");
  lcd.print(fanPWM);
  lcd.print("      ");

  // ---------- Serial Debug ----------
  Serial.print("Dist=");
  Serial.print(dist);
  Serial.print(" cm, Temp=");
  Serial.print(temp);
  Serial.print(" C, PWM=");
  Serial.println(fanPWM);

  delay(300);
}
