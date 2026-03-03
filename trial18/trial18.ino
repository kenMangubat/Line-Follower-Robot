#include <QTRSensors.h>

// ============================================================
// PIN DEFINITIONS
// ============================================================
#define SENSOR_COUNT 8
uint8_t sensorPins[SENSOR_COUNT] = {A0, A1, A2, A3, A4, A5, A6, A7};

#define IR_EMITTER_PIN 8
#define START_BUTTON   2

#define IN1 9   // Right Motor PWM A
#define IN2 6   // Right Motor PWM B
#define IN3 5   // Left Motor PWM A
#define IN4 3   // Left Motor PWM B

// ============================================================
// PID CONSTANTS
// ============================================================
float Kp = 0.10;
float Ki = 0.0003;
float Kd = 1.7;

// ============================================================
// MOTOR SPEED SETTINGS
// ============================================================
#define BASE_SPEED      117
#define MAX_SPEED       150
#define MIN_SPEED         0
#define TURN_SPEED       184
#define LOST_DELAY       103  // ms before activating search

// ============================================================
// DIRECTION TRACKING
// ============================================================
enum Direction { NONE, TURNING_LEFT, TURNING_RIGHT };
Direction lastTurnDirection = NONE;

// ============================================================
// LOST LINE TIMING
// ============================================================
unsigned long lineLostTime = 0;
bool          lineLostFlag = false;

// ============================================================
// GLOBAL VARIABLES
// ============================================================
QTRSensors qtr;
uint16_t sensorValues[SENSOR_COUNT];

float lastError    = 0;
float integral     = 0;
int   lastPosition = 3500;

// ============================================================
// MOTOR CONTROL
// ============================================================
void setMotor(uint8_t pinA, uint8_t pinB, int speed) {
  speed = constrain(speed, -255, 255);
  if (speed > 0) {
    analogWrite(pinA, speed);
    analogWrite(pinB, 0);
  } else if (speed < 0) {
    analogWrite(pinA, 0);
    analogWrite(pinB, -speed);
  } else {
    analogWrite(pinA, 0);
    analogWrite(pinB, 0);
  }
}

void setLeftMotor(int speed)  { setMotor(IN3, IN4, speed); }
void setRightMotor(int speed) { setMotor(IN1, IN2, speed); }
void stopMotors()             { setLeftMotor(0); setRightMotor(0); }

// ============================================================
// CHECK IF ANY SENSOR SEES THE LINE
// ============================================================
bool lineDetected() {
  for (int i = 0; i < SENSOR_COUNT; i++) {
    if (sensorValues[i] > 300) return true;
  }
  return false;
}

// ============================================================
// SEARCH ROUTINE — runs forever until line is found
// ============================================================
void searchForLine() {
  Serial.println("Searching in last direction...");

  while (true) {
    qtr.readLineBlack(sensorValues);

    if (lineDetected()) {
      stopMotors();
      Serial.println("Line found! Resuming...");
      lineLostFlag = false;
      lineLostTime = 0;
      delay(100);
      return;
    }

    if (lastTurnDirection == TURNING_LEFT) {
      setLeftMotor(-TURN_SPEED);
      setRightMotor( TURN_SPEED);
      Serial.println("Searching LEFT...");
    } else if (lastTurnDirection == TURNING_RIGHT) {
      setLeftMotor( TURN_SPEED);
      setRightMotor(-TURN_SPEED);
      Serial.println("Searching RIGHT...");
    } else {
      setLeftMotor( TURN_SPEED);
      setRightMotor(-TURN_SPEED);
      Serial.println("No history — searching RIGHT default...");
    }

    delay(10);
  }
}

// ============================================================
// CALIBRATION
// ============================================================
void calibrateSensors() {
  Serial.println("=================================");
  Serial.println("  AUTO CALIBRATION STARTING...  ");
  Serial.println("  Place robot ON the line!       ");
  Serial.println("  Starting in 3 seconds...       ");
  Serial.println("=================================");

  for (int i = 3; i > 0; i--) {
    Serial.print(i); Serial.println("...");
    delay(1000);
  }

  Serial.println("Calibrating! Sweeping over line...");

  for (int i = 0; i < 400; i++) {
    if (i < 100 || i >= 300) {
      setLeftMotor( 70);
      setRightMotor(-70);
    } else {
      setLeftMotor(-70);
      setRightMotor( 70);
    }
    qtr.calibrate();
    delay(10);
  }

  stopMotors();
  Serial.println("Calibration complete!");
}

// ============================================================
// WAIT FOR BUTTON PRESS
// ============================================================
void waitForButton() {
  Serial.println("=================================");
  Serial.println("  Robot ready on starting line.  ");
  Serial.println("  Press button to start!         ");
  Serial.println("=================================");

  while (digitalRead(START_BUTTON) == HIGH) {
    delay(10);
  }

  delay(50);
  while (digitalRead(START_BUTTON) == LOW) {
    delay(10);
  }

  Serial.println("Button pressed! Starting...");
  delay(500);
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(9600);

  qtr.setTypeAnalog();
  qtr.setSensorPins(sensorPins, SENSOR_COUNT);
  qtr.setEmitterPin(IR_EMITTER_PIN);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(START_BUTTON, INPUT_PULLUP);

  stopMotors();

  calibrateSensors();
  waitForButton();

  Serial.println("Following line...");
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {
  uint16_t position = qtr.readLineBlack(sensorValues);

  // ── Lost-line detection ───────────────────────────────────
  if (!lineDetected()) {
    if (!lineLostFlag) {
      lineLostFlag = true;
      lineLostTime = millis();
      Serial.println("Line lost — waiting before search...");
    }

    if (millis() - lineLostTime < LOST_DELAY) {
      setLeftMotor(BASE_SPEED);
      setRightMotor(BASE_SPEED);
      return;
    }

    searchForLine();
    return;
  }

  // Line detected — reset lost flag
  lineLostFlag = false;
  lineLostTime = 0;

  // ── PID Calculation ───────────────────────────────────────
  float error = (float)position - 3500.0;

  integral += error;
  integral  = constrain(integral, -5000, 5000);

  float derivative = error - lastError;
  float correction = (Kp * error) + (Ki * integral) + (Kd * derivative);

  lastError    = error;
  lastPosition = position;

  // ── Track last turn direction ──────────────────────────────
  if (error > 200) {
    lastTurnDirection = TURNING_RIGHT;
  } else if (error < -200) {
    lastTurnDirection = TURNING_LEFT;
  }

  // ── Apply correction to motors ─────────────────────────────
  int leftSpeed  = (int)(BASE_SPEED + correction);
  int rightSpeed = (int)(BASE_SPEED - correction);

  leftSpeed  = constrain(leftSpeed,  MIN_SPEED, MAX_SPEED);
  rightSpeed = constrain(rightSpeed, MIN_SPEED, MAX_SPEED);

  setLeftMotor(leftSpeed);
  setRightMotor(rightSpeed);

  // ── Debug ──────────────────────────────────────────────────
  Serial.print("Pos: ");  Serial.print(position);
  Serial.print(" Err: "); Serial.print(error);
  Serial.print(" Dir: "); Serial.print(lastTurnDirection == TURNING_LEFT ? "L" : "R");
  Serial.print(" L: ");   Serial.print(leftSpeed);
  Serial.print(" R: ");   Serial.println(rightSpeed);
}