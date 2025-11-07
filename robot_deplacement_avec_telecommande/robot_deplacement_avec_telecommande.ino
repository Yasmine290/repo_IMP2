/*
   === Robot ForestData – Télécommandé calibré ===
   Commandes via XBee :
     a = avancer, r = reculer, g = tourner gauche, d = tourner droite, s = stop
   Sabertooth 2x12RC :
     S1(pin8) = FWD, S2(pin9) = TURN
   Capteurs :
     LIDAR-Lite v2 (I2C A4/A5)
     Servo balayage (pin7)
     Ultrason SRF05 (Trig=2, Echo=3)
   Encodeurs :
     Droite : 10(A), 11(B)
     Gauche : 12(A), 13(B)
*/

#include <Wire.h>
#include <Servo.h>

// ==================== CONFIGURATION =====================
Servo saberFWD, saberTURN;      // Sabertooth canaux R/C
Servo lidarServo;               // Servo du LiDAR

#define LIDAR_ADDR 0x62         // Adresse I2C du LiDAR-Lite v2
#define TRIG_PIN 2
#define ECHO_PIN 3

// Encodeurs
#define ENC_DROITE_A 10
#define ENC_DROITE_B 11
#define ENC_GAUCHE_A 12
#define ENC_GAUCHE_B 13

volatile long ticksDroite = 0;
volatile long ticksGauche = 0;

// === Paramètres calibrés ===
const int SPEED_FORWARD = 1600;   // vitesse avant (modérée)
const int SPEED_REVERSE = 1400;   // vitesse arrière (modérée)
const int TURN_DELTA    = 80;     // amplitude du virage (petite)
int fwdPulse  = 1500;             // signal moteur avant/arrière
int turnPulse = 1500;             // signal direction

// Sécurité
unsigned long lastCmdTime = 0;
const unsigned long TIMEOUT = 600; // arrêt auto si plus de 0.6 s sans commande

// JSON / Scan LiDAR
const int STEP_DEG = 10;
const unsigned long SCAN_INTERVAL = 2000;
unsigned long lastScan = 0;
long robotId = 1;

// =========================================================

// ---- ENCODEURS ----
void encoderDroiteA() { ticksDroite++; }
void encoderGaucheA() { ticksGauche++; }

// ---- LECTURE LIDAR-LITE v2 ----
int readLidarDistance() {
  Wire.beginTransmission(LIDAR_ADDR);
  Wire.write(0x00);
  Wire.write(0x04);
  Wire.endTransmission();
  delay(25);

  Wire.beginTransmission(LIDAR_ADDR);
  Wire.write(0x8f);
  Wire.endTransmission(false);
  Wire.requestFrom(LIDAR_ADDR, 2, true);

  int dist = 0;
  if (Wire.available() >= 2)
    dist = (Wire.read() << 8) | Wire.read();
  return dist;
}

// ---- LECTURE ULTRASON ----
long readUltrasonicCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration / 58;
}

// ---- COMMANDES DE MOUVEMENT ----
void avancer() {
  fwdPulse = SPEED_FORWARD;
  turnPulse = 1500;
}
void reculer() {
  fwdPulse = SPEED_REVERSE;
  turnPulse = 1500;
}
void tournerGauche() {
  fwdPulse = SPEED_FORWARD;
  turnPulse = 1500 - TURN_DELTA;
}
void tournerDroite() {
  fwdPulse = SPEED_FORWARD;
  turnPulse = 1500 + TURN_DELTA;
}
void stopRobot() {
  fwdPulse = 1500;
  turnPulse = 1500;
}

// ---- ENVOI JSON ----
void envoyerJSON() {
  Serial.print("{");
  Serial.print("\"timestamp\":"); Serial.print(millis()); Serial.print(",");
  Serial.print("\"robot_id\":"); Serial.print(robotId); Serial.print(",");
  Serial.print("\"ticks_droite\":"); Serial.print(ticksDroite); Serial.print(",");
  Serial.print("\"ticks_gauche\":"); Serial.print(ticksGauche); Serial.print(",");
  Serial.print("\"ultrasonic_cm\":"); Serial.print(readUltrasonicCM()); Serial.print(",");
  Serial.print("\"lidar_scan\":[");

  bool first = true;
  for (int angle = 0; angle <= 180; angle += STEP_DEG) {
    lidarServo.write(angle);
    delay(50);
    int dist = readLidarDistance();
    if (!first) Serial.print(",");
    Serial.print("{\"angle\":"); Serial.print(angle);
    Serial.print(",\"distance_cm\":"); Serial.print(dist);
    Serial.print("}");
    first = false;
  }
  Serial.print("]}");
  Serial.println();
}

// =========================================================

void setup() {
  Serial.begin(57600);
  Wire.begin();

  // Sabertooth
  saberFWD.attach(8);
  saberTURN.attach(9);
  stopRobot();

  // Servo LiDAR
  lidarServo.attach(7);
  lidarServo.write(90);

  // Encodeurs
  pinMode(ENC_DROITE_A, INPUT_PULLUP);
  pinMode(ENC_DROITE_B, INPUT_PULLUP);
  pinMode(ENC_GAUCHE_A, INPUT_PULLUP);
  pinMode(ENC_GAUCHE_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_DROITE_A), encoderDroiteA, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_GAUCHE_A), encoderGaucheA, RISING);

  // Ultrason
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  lastCmdTime = millis();
  lastScan = millis();
  delay(1000);
}

// =========================================================

void loop() {
  // === Lecture XBee ===
  if (Serial.available()) {
    char cmd = Serial.read();
    switch (cmd) {
      case 'a': avancer(); break;
      case 'r': reculer(); break;
      case 'g': tournerGauche(); break;
      case 'd': tournerDroite(); break;
      case 's': stopRobot(); break;
    }
    lastCmdTime = millis();
  }

  // === PWM continu (50 Hz) ===
  saberFWD.writeMicroseconds(fwdPulse);
  saberTURN.writeMicroseconds(turnPulse);
  delay(20);

  // === Sécurité : arrêt auto ===
  if (millis() - lastCmdTime > TIMEOUT) {
    stopRobot();
  }

  // === Scan périodique ===
  if (millis() - lastScan > SCAN_INTERVAL) {
    envoyerJSON();
    lastScan = millis();
  }
}
