#include <ESP32Servo.h>

// ================= ОТЛАДКА =================
#define DEBUG 1

#if DEBUG
  #define DBG(x)    Serial.print(x)
  #define DBGLN(x)  Serial.println(x)
  #define DBGF(...) Serial.printf(__VA_ARGS__)
#else
  #define DBG(x)
  #define DBGLN(x)
  #define DBGF(...)
#endif

// ================= ПИНЫ =================
const int COIN_SENSOR_PIN = 34;   // щелевой датчик (аналог)
const int HALL_PIN        = 35;   // датчик Холла (аналог)
const int RELAY_PIN       = 27;   // реле барабанов
const int SERVO_PIN       = 18;   // серва выдачи
const int DRUM_SENSOR_PIN = 32;   // оптодатчик барабана (ADC1_CH4)

// ================= ПОРОГИ =================
const int COIN_THRESHOLD   = 1000;  // > порога = монета в щели
const int HALL_PRESSED     = 2200;
const int HALL_RELEASED    = 2100;

// ================= ВРЕМЕНА =================
const unsigned long SPIN_MS     = 5000;
const unsigned long MOVE_MS     = 700;
const unsigned long HOLD_MS     = 300;
const unsigned long EXTRA_LOG_MS = 10000;   // печатать ещё 10 с после вращения

// ================= СЕРВА =================
const int ANGLE_HOME     = 0;
const int ANGLE_DISPENSE = 180;
Servo myServo;

// ================= РЫЧАГ =================
bool leverPressed = false;

// ================= БАРАБАН =================
volatile unsigned long drumPulses = 0;
volatile unsigned long monitorUntil = 0;   // до какого millis() печатать P32

void IRAM_ATTR drumPulseISR() {
  drumPulses++;
}

// -------------------------------------------------
// Аналоговый монитор пина 32 — печатает во время
// вращения и ещё EXTRA_LOG_MS после остановки
// -------------------------------------------------
void drumMonitorTask(void *pv) {
  while (true) {
    if (millis() < monitorUntil) {
      int value = analogRead(DRUM_SENSOR_PIN);
#if DEBUG
      DBGF("[P32] %lu ms -> %d\n", millis(), value);
#endif
      delay(20);   // 50 Гц
    } else {
      delay(50);   // в покое — спим
    }
  }
}

// -------------------------------------------------
bool readLever() {
  int raw = analogRead(HALL_PIN);
  bool before = leverPressed;
  if (raw > HALL_PRESSED)  leverPressed = true;
  if (raw < HALL_RELEASED) leverPressed = false;

#if DEBUG
  if (before != leverPressed) {
    DBGF("[HALL] raw=%d -> %s\n", raw, leverPressed ? "PRESSED" : "RELEASED");
  }
#endif
  return leverPressed;
}

// -------------------------------------------------
void waitForCoin() {
  DBGLN("[STEP 1] wait coin...");
  bool prev = false;
  while (true) {
    int raw = analogRead(COIN_SENSOR_PIN);
    bool now = (raw > COIN_THRESHOLD);
    if (now && !prev) {
      DBGF("[STEP 1] coin detected! raw=%d\n", raw);
      return;
    }
    prev = now;
    delay(1);
  }
}

// -------------------------------------------------
void waitForLeverCycle() {
  DBGLN("[STEP 2] wait lever press...");
  while (!readLever()) delay(5);

  DBGLN("[STEP 2] lever pressed, wait release...");
  while (readLever()) delay(5);

  DBGLN("[STEP 2] lever released");
}

// -------------------------------------------------
void spinDrums() {
  drumPulses = 0;
  monitorUntil = millis() + SPIN_MS + EXTRA_LOG_MS;   // печать: спин + 10 с

  DBGF("[STEP 3] relay ON, spin %lu ms (logging %lu ms total)\n",
       SPIN_MS, SPIN_MS + EXTRA_LOG_MS);
  digitalWrite(RELAY_PIN, HIGH);
  delay(SPIN_MS);
  digitalWrite(RELAY_PIN, LOW);

  DBGF("[STEP 4] relay OFF, drums stopped, pulses=%lu\n", drumPulses);
}

// -------------------------------------------------
void dispenseCoin() {
  DBGF("[STEP 5] servo -> %d\n", ANGLE_DISPENSE);
  myServo.write(ANGLE_DISPENSE);
  delay(MOVE_MS);
  delay(HOLD_MS);

  DBGF("[STEP 5] servo -> %d (home)\n", ANGLE_HOME);
  myServo.write(ANGLE_HOME);
  delay(MOVE_MS);

  DBGLN("[STEP 5] payout done, cycle complete\n");
}

// ================= SETUP =================
void setup() {
#if DEBUG
  Serial.begin(115200);
  delay(200);
#endif

  pinMode(COIN_SENSOR_PIN, INPUT);
  pinMode(HALL_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  pinMode(DRUM_SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(DRUM_SENSOR_PIN), drumPulseISR, FALLING);

  xTaskCreatePinnedToCore(drumMonitorTask, "drumMon", 4096, NULL, 1, NULL, 0);

  myServo.attach(SERVO_PIN);
  delay(1500);
  myServo.write(ANGLE_HOME);
  delay(1000);

  DBGLN("=== Slot machine ready ===");
  DBGF("coin pin=%d threshold=%d (> = coin)\n", COIN_SENSOR_PIN, COIN_THRESHOLD);
  DBGF("hall pin=%d  press>%d  release<%d\n", HALL_PIN, HALL_PRESSED, HALL_RELEASED);
  DBGF("relay pin=%d  spin=%lu ms  extra log=%lu ms\n", RELAY_PIN, SPIN_MS, EXTRA_LOG_MS);
  DBGF("servo pin=%d  home=%d  dispense=%d\n", SERVO_PIN, ANGLE_HOME, ANGLE_DISPENSE);
  DBGF("drum sensor pin=%d (logs during spin + %lu ms after)\n", DRUM_SENSOR_PIN, EXTRA_LOG_MS);
}

// ================= LOOP =================
void loop() {
  waitForCoin();
  waitForLeverCycle();
  spinDrums();
  dispenseCoin();
}