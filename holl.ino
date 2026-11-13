// ============================================
// Усреднение 1000 значений с GPIO34
// ============================================

const int SENSOR_PIN = 34;
const int SAMPLES = 1000;

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(SENSOR_PIN, INPUT);
  Serial.println("Averaging 1000 samples per reading...");
}

void loop() {
  unsigned long t0 = millis();

  long rawSum = 0;
  long mvSum  = 0;

  for (int i = 0; i < SAMPLES; i++) {
    rawSum += analogRead(SENSOR_PIN);
    mvSum  += analogReadMilliVolts(SENSOR_PIN);
  }

  int rawAvg = rawSum / SAMPLES;
  int mvAvg  = mvSum  / SAMPLES;
  unsigned long elapsed = millis() - t0;

  Serial.print("avg raw = ");
  Serial.print(rawAvg);
  Serial.print("\tavg mV = ");
  Serial.print(mvAvg);
  Serial.print("\t(");
  Serial.print(elapsed);
  Serial.println(" ms)");
}