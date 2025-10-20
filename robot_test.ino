#include <Wire.h>
#include <Servo.h>

// === LiDAR Lite v3 (I2C) ===
#define LIDAR_ADDR 0x62
#define REG_ACQ_COMMAND 0x00
#define REG_DISTANCE 0x8f
#define ACQ_COMMAND 0x04

// === Capteur Ultrason SRF05 ===
const int PIN_TRIG = 2;
const int PIN_ECHO = 3;

// === Servo pour rotation LiDAR ===
Servo servoLidar;
const int PIN_SERVO = 7;
int angleServo = 0;

// === Moteurs (Sabertooth RC mode) ===
Servo throttle;
Servo steering;
const int PIN_THROTTLE = 8;
const int PIN_STEERING = 9;

// === Constantes moteur ===
const int THROTTLE_STOP = 1500;
const int THROTTLE_FWD  = 1550;
const int THROTTLE_REV  = 1450;
const int STEER_CENTER  = 1500;
const int STEER_LEFT    = 1300;
const int STEER_RIGHT   = 1700;

// === Variables globales ===
long distanceLidar = 0;
long distanceUltrason = 0;
float posX = 50.0;      // position initiale (centrée)
float posY = 50.0;
float orientation = 0;  // en degrés

void writeToLidar(byte reg, byte value) {
  Wire.beginTransmission(LIDAR_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int readLidarDistance() {
  Wire.beginTransmission(LIDAR_ADDR);
  Wire.write(REG_DISTANCE);
  Wire.endTransmission();
  Wire.requestFrom(LIDAR_ADDR, 2);
  if (Wire.available() >= 2) {
    int highByte = Wire.read();
    int lowByte = Wire.read();
    return (highByte << 8) + lowByte;
  }
  return -1;
}

long readUltrason() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long duration = pulseIn(PIN_ECHO, HIGH, 20000);
  long distance = duration * 0.034 / 2;
  return distance;
}

void avancer() {
  throttle.writeMicroseconds(THROTTLE_FWD);
  steering.writeMicroseconds(STEER_CENTER);
}

void reculer() {
  throttle.writeMicroseconds(THROTTLE_REV);
  steering.writeMicroseconds(STEER_CENTER);
}

void arreter() {
  throttle.writeMicroseconds(THROTTLE_STOP);
}

void tournerGauche() {
  throttle.writeMicroseconds(THROTTLE_FWD);
  steering.writeMicroseconds(STEER_LEFT);
  orientation -= 15;  // met à jour l’orientation estimée
}

void tournerDroite() {
  throttle.writeMicroseconds(THROTTLE_FWD);
  steering.writeMicroseconds(STEER_RIGHT);
  orientation += 15;
}

// === Setup ===
void setup() {
  Serial.begin(9600);
  Wire.begin();
  servoLidar.attach(PIN_SERVO);
  throttle.attach(PIN_THROTTLE);
  steering.attach(PIN_STEERING);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  Serial.println("Robot prêt (avec position).");
}

// === Boucle principale ===
void loop() {
  for (angleServo = 0; angleServo <= 180; angleServo += 15) {
    servoLidar.write(angleServo);
    delay(100);

    writeToLidar(REG_ACQ_COMMAND, ACQ_COMMAND);
    delay(20);
    distanceLidar = readLidarDistance();
    distanceUltrason = readUltrason();

    // --- Envoi au PC (JSON complet) ---
    Serial.print("{\"angle_deg\":");
    Serial.print(angleServo);
    Serial.print(",\"distance_cm\":");
    Serial.print(distanceLidar);
    Serial.print(",\"ultrason_cm\":");
    Serial.print(distanceUltrason);
    Serial.print(",\"x\":");
    Serial.print(posX, 1);
    Serial.print(",\"y\":");
    Serial.print(posY, 1);
    Serial.print(",\"orientation_deg\":");
    Serial.print(orientation);
    Serial.println("}");

    // --- Déplacement simple ---
    if (distanceUltrason < 25 && distanceUltrason > 0) {
      arreter();
      delay(200);
      reculer();
      delay(400);
      tournerDroite();
      delay(400);
    } else {
      avancer();
      // mise à jour simple de la position
      posX += 0.5 * cos(orientation * PI / 180.0);
      posY += 0.5 * sin(orientation * PI / 180.0);
    }
  }
}
