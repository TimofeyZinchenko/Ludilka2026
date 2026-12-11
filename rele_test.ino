// ================= ПИНЫ РЕЛЕ =================
// Расположены подряд на правой стороне ESP32
const int NUM_MAGNETS = 5;
const int MAG_PINS[NUM_MAGNETS] = {13, 14, 27, 26, 25};

// ================= ТАЙМИНГИ =================
const unsigned long ON_TIME_MS  = 1500; // Сколько держим включённым
const unsigned long OFF_TIME_MS = 700;  // Пауза перед следующим

void setup() {
  Serial.begin(115200);
  Serial.println("=== Тест последовательного включения реле ===");

  // Настраиваем пины и сразу выключаем все реле
  for (int i = 0; i < NUM_MAGNETS; i++) {
    pinMode(MAG_PINS[i], OUTPUT);
    
    // ВАЖНО: Для модулей реле с оптопарой (как на твоем фото) 
    // выключенное состояние — это HIGH (Active-LOW).
    // NO (Normally Open) контакт будет разомкнут, магнит обесточен.
    // Если реле щелкают сразу при включении платы — поменяйте на LOW.
    digitalWrite(MAG_PINS[i], HIGH); 
  }
}

void loop() {
  // Проходим по всем 5 реле
  for (int i = 0; i < NUM_MAGNETS; i++) {
    Serial.print("Включаю магнит №");
    Serial.println(i + 1);
    
    // 1. Включаем реле (LOW замыкает NO контакт)
    digitalWrite(MAG_PINS[i], LOW); 
    delay(ON_TIME_MS); // Ждем 1.5 секунды
    
    // 2. Выключаем реле (HIGH размыкает NO контакт)
    digitalWrite(MAG_PINS[i], HIGH);
    delay(OFF_TIME_MS); // Пауза 0.7 секунды перед следующим
  }
  
  Serial.println("Все 5 магнитов отработали. Пауза 2 сек...\n");
  delay(2000); // Пауза, чтобы понять, что цикл начался заново
}