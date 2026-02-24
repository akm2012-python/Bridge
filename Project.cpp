#include "HX711.h"
#include <math.h>

// ---------------- PIN DEFINITIONS ----------------
#define DT 3
#define SCK 2
#define CRACK_PIN 4

#define GREEN_LED 8
#define YELLOW_LED 9
#define RED_LED 10
#define BUZZER 11

HX711 scale;

// ---------------- AI MODEL COEFFICIENTS ----------------
float a = 0.035;   // Weight effect
float b = 4.5;     // Crack effect (strong)
float d = -6.0;    // Bias

// ---------------- FATIGUE SYSTEM ----------------
float fatigueIndex = 0;

void setup() {

  Serial.begin(9600);

  pinMode(CRACK_PIN, INPUT_PULLUP);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  scale.begin(DT, SCK);
  scale.set_scale(2280.f);   // Adjust after calibration
  scale.tare();

  Serial.println("=======================================");
  Serial.println(" AI SMART BRIDGE MONITORING SYSTEM ");
  Serial.println("=======================================");
}

void loop() {

  // ---------- CHECK HX711 ----------
  if (!scale.is_ready()) {
    Serial.println("HX711 not detected!");
    delay(1000);
    return;
  }

  // ---------- READ WEIGHT ----------
  float weight = scale.get_units(10);  // stable averaging
  if(weight < 0) weight = 0;

  int crack = digitalRead(CRACK_PIN) == LOW ? 1 : 0;

  // ---------- FATIGUE + RECOVERY ----------
  if(weight > 0.5) {
    fatigueIndex += weight * 0.02;
  } else {
    fatigueIndex -= 0.1;  // small recovery
  }

  if(fatigueIndex < 0) fatigueIndex = 0;
  if(fatigueIndex > 100) fatigueIndex = 100;

  float remainingLife = 100 - fatigueIndex;

  // ---------- AI LOGISTIC MODEL ----------
  float z = (a * weight) + (b * crack) + d;
  float risk = 1.0 / (1.0 + exp(-z));
  float riskPercent = risk * 100;

  // ---------- DECISION SYSTEM ----------
  String status;

  if(remainingLife <= 10) {
    redMode();
    status = "STRUCTURE NEAR FAILURE";
  }
  else if(crack == 1) {
    redMode();
    status = "CRITICAL - Crack Detected";
  }
  else if(riskPercent < 40) {
    greenMode();
    status = "SAFE";
  }
  else if(riskPercent < 70) {
    yellowMode();
    status = "WARNING";
  }
  else {
    redMode();
    status = "DANGER";
  }

  // ---------- SERIAL OUTPUT ----------
  Serial.println("---------------------------------------");
  Serial.print("Load: ");
  Serial.print(weight);
  Serial.println(" kg");

  Serial.print("Crack: ");
  Serial.println(crack ? "YES" : "NO");

  Serial.print("AI Risk Level: ");
  Serial.print(riskPercent);
  Serial.println(" %");

  Serial.print("Fatigue Index: ");
  Serial.print(fatigueIndex);
  Serial.println(" %");

  Serial.print("Remaining Structural Life: ");
  Serial.print(remainingLife);
  Serial.println(" %");

  Serial.print("Traffic Status: ");
  Serial.println(status);

  delay(1000);
}

// ---------- TRAFFIC MODES ----------

void greenMode() {
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  noTone(BUZZER);
}

void yellowMode() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  tone(BUZZER, 1000);
}

void redMode() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  tone(BUZZER, 2000);
}
