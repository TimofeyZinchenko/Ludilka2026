#include <ESP32Servo.h>

const int SERVO_PIN = 18;        // сигнал серво

const int ANGLE_HOME     = 0;    // исходное (дырка сверху)
const int ANGLE_DISPENSE = 180;  // выдача

const unsigned long MOVE_MS = 700;   // время на ход 0 -> 180
const unsigned long HOLD_MS = 300;   // пауза в крайнем положении

Servo myServo;
bool busy = false;               // защита от повторного запуска, пока крутится

void setup() {
  Serial.begin(115200);
  delay(200);

  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(ANGLE_HOME);
  delay(1000);

  Serial.println("Ready. Send 'r' (or 'R') to dispense.");
}

void dispense() {
  Serial.println("Dispensing...");

  myServo.write(ANGLE_DISPENSE);
  delay(MOVE_MS);
  delay(HOLD_MS);

  myServo.write(ANGLE_HOME);
  delay(MOVE_MS);

  Serial.println("Done.");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();

    if ((c == 'r' || c == 'R') && !busy) {
      busy = true;
      dispense();
      busy = false;
    }
  }
  delay(10);
}