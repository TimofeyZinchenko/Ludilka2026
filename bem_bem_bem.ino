#include <DFPlayerMini_Fast.h>

// ================= НАСТРОЙКИ ПИНОВ =================
// Выбираем свободный пин для реле двигателя (магниты заняли 13, 14, 27, 26, 25)
const int PIN_MOTOR_RELAY = 32; 

// Пины DFPlayer (UART2)
#define PIN_DF_RX   17
#define PIN_DF_TX   16

// ================= ОБЪЕКТЫ =================
HardwareSerial dfSerial(2);
DFPlayerMini_Fast myDFPlayer;

// ================= НАСТРОЙКИ ВРЕМЕНИ =================
const unsigned long MOTOR_ON_TIME_MS = 10000; // 10 секунд работы двигателя
const unsigned long PAUSE_TIME_MS    = 5000;  // 5 секунд паузы перед новым запуском

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ТЕСТ: ДВИГАТЕЛЬ + МУЗЫКА ===");

  // --- Инициализация реле ---
  pinMode(PIN_MOTOR_RELAY, OUTPUT);
  // Изначально выключаем (HIGH = OFF для ваших реле)
  digitalWrite(PIN_MOTOR_RELAY, HIGH); 
  Serial.println("Реле мотора готово (PIN 32)");

  // --- Инициализация DFPlayer ---
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  delay(300);
  myDFPlayer.begin(dfSerial, false);
  delay(500);
  
  // Устанавливаем громкость (от 0 до 30)
  for (int i = 0; i < 3; i++) {
    myDFPlayer.volume(30);
    delay(100);
  }
  Serial.println("DFPlayer готов");
}

void loop() {
  Serial.println("\n--- Запуск двигателя на 10 сек ---");
  
  // 1. Включаем реле (LOW = ON)
  digitalWrite(PIN_MOTOR_RELAY, LOW);
  
  // 2. Включаем музыку: папка 02, трек 001
  myDFPlayer.playFolder(2, 1); 
  
  // 3. Ждем 10 секунд
  delay(MOTOR_ON_TIME_MS);
  
  // 4. Выключаем реле (HIGH = OFF)
  digitalWrite(PIN_MOTOR_RELAY, HIGH);
  
  // 5. Останавливаем музыку (чтобы не играла во время паузы)
  myDFPlayer.stop();
  
  Serial.println("--- Двигатель остановлен. Пауза 5 сек ---");
  delay(PAUSE_TIME_MS);
}