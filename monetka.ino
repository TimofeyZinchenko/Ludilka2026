// ============================================
// Щелевой датчик на GPIO34 (аналоговый режим, инвертированный)
// Пусто  -> высокое значение (~4095)
// Объект -> низкое значение   (~0)
// Непрерывно отслеживает каждый пролёт объекта.
// ============================================

const int SENSOR_PIN = 34;
const int THRESHOLD  = 1000;   // ниже этого = "объект в щели"
                               // подберите: объект даёт ~0, пусто ~4000 -> 1000..2000 ок

bool objectPresent = false;    // текущее состояние (для детекции фронта)
unsigned long lastEvent = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(SENSOR_PIN, INPUT);

  Serial.println("Slot sensor ready. Continuous mode.");
  Serial.print("Threshold (trigger if value < ");
  Serial.print(THRESHOLD);
  Serial.println(")");
}

void loop() {
  int value = analogRead(SENSOR_PIN);   // 0..4095

  // Объект в щели?
  bool nowPresent = (value < THRESHOLD);

  // Реагируем только на ПЕРЕХОД "пусто -> объект"
  if (nowPresent && !objectPresent) {
    lastEvent = millis();
    Serial.print(">>> OBJECT PASSED! value = ");
    Serial.println(value);
  }

  objectPresent = nowPresent;

  delay(1);   // минимальная пауза
}