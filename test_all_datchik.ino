// ================= ПИНЫ ДАТЧИКОВ =================
// Оптодатчики барабанов (Аналоговые)
const int NUM_DRUMS = 5;
const int DRUM_PINS[NUM_DRUMS] = {32, 33, 34, 35, 15}; 

// Датчик Холла / Рычаг (Аналоговый)
const int PIN_HALL = 4;

// Датчик монеты (Цифровой)
const int PIN_COIN = 19;

// ================= НАСТРОЙКИ =================
const int SAMPLES = 1000; // Количество замеров для усреднения

// Переменная для отслеживания предыдущего состояния монеты
int lastCoinState = LOW;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ТЕСТ ВСЕХ ДАТЧИКОВ ===");
  Serial.println("1. Крутите барабаны.");
  Serial.println("2. Нажимайте на рычаг.");
  Serial.println("3. Проведите монету через щель.\n");

  // Настройка пинов
  for (int i = 0; i < NUM_DRUMS; i++) {
    pinMode(DRUM_PINS[i], INPUT);
  }
  pinMode(PIN_HALL, INPUT);
  // Датчик монеты: подтяжка вниз, срабатывание по HIGH
  pinMode(PIN_COIN, INPUT_PULLDOWN); 
}

// Функция для усреднения аналогового сигнала
int readAnalogAvg(int pin, int samples) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
  }
  return sum / samples;
}

void loop() {
  // ================= 1. БАРАБАНЫ =================
  Serial.print("[БАРАБАНЫ] ");
  for (int i = 0; i < NUM_DRUMS; i++) {
    int val = readAnalogAvg(DRUM_PINS[i], SAMPLES);
    Serial.printf("GPIO %d: %4d | ", DRUM_PINS[i], val);
  }
  Serial.println();

  // ================= 2. РЫЧАГ (ХОЛЛ) =================
  int hallVal = readAnalogAvg(PIN_HALL, SAMPLES);
  Serial.printf("[РЫЧАГ]    GPIO %d: %4d ", PIN_HALL, hallVal);
  
  // Выводим текстовое состояние для удобства
  if (hallVal > 2200) {
    Serial.println("(НАЖАТ)");
  } else if (hallVal < 2100) {
    Serial.println("(ОТЖАТ)");
  } else {
    Serial.println("(СЕРЕДИНА/ШУМ)");
  }

  // ================= 3. МОНЕТА =================
  int coinState = digitalRead(PIN_COIN);
  Serial.printf("[МОНЕТА]   GPIO %d: %s", PIN_COIN, coinState == HIGH ? "HIGH (1)" : "LOW  (0)");
  
  // Детектор фронта: если было LOW, а стало HIGH — монета пролетела!
  if (coinState == HIGH && lastCoinState == LOW) {
    Serial.print("  <--- МОНЕТА ПРОЛЕТЕЛА!");
  }
  Serial.println();
  
  // Запоминаем состояние для следующего круга
  lastCoinState = coinState;

  Serial.println("---------------------------------------------------------");
  delay(500); // Пауза между полными опросами
}