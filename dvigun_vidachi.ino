#include <ESP32Servo.h>

const int SENSOR_PIN = 34;   // датчик монеты (LOW = монета)
const int SERVO_PIN  = 18;   // сигнал серво

const int ANGLE_HOME = 0;    // исходное (дырка сверху)
const int ANGLE_DISPENSE = 180;  // выдача (или сколько нужно)

const unsigned long COIN_DELAY_MS = 1500;   // пока монета долетит до колеса
const unsigned long MOVE_MS       = 700;    // время на ход 0 -> 180
const unsigned long HOLD_MS       = 300;    // пауза в крайнем положении

Servo myServo;

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);

  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(ANGLE_HOME);     // сразу в исходное
  delay(1000);
}

void loop() {
  // 1) Монета пролетела
  if (digitalRead(SENSOR_PIN) == HIGH) {
    Serial.println("COIN");

    // 2) Ждём, пока долетит до раздатчика
    delay(COIN_DELAY_MS);

    // 3) Крутим вперёд — монета выпадает
    myServo.write(ANGLE_DISPENSE);
    delay(MOVE_MS);

    // 4) Чуть держим
    delay(HOLD_MS);

    // 5) Возврат домой — ТОЧНО в 0°
    myServo.write(ANGLE_HOME);
    delay(MOVE_MS);

    // 6) loop() сам ждёт следующую монету
  }
  delay(1);
}