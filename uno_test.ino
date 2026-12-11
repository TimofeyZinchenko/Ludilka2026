#include <MD_MAX72xx.h>
#include <SPI.h>

// --- Пины подключения согласно вашему запросу ---
#define DIN_PIN   12
#define CLK_PIN   11
#define CS_PIN    10

// --- Количество матриц в цепочке ---
#define MAX_DEVICES 10

// --- Тип оборудования ---
// Для большинства готовых модулей (FC-16) подходит GENERIC или PAROLA_HW.
// Если изображение будет «зеркальным» или не на той стороне, попробуйте
// другие варианты: MD_MAX72XX::FC16_HW, MD_MAX72XX::PAROLA_HW, MD_MAX72XX::GENERIC
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW

// Создаём объект для работы с цепочкой
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, DIN_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

void setup() {
  Serial.begin(9600);
  Serial.println("Тест 9x MAX7219 (MD_MAX72XX) начат...");

  // Инициализация цепочки
  mx.begin();

  // Устанавливаем среднюю яркость (0–15)
  mx.control(MD_MAX72XX::INTENSITY, 8);

  // Очищаем все дисплеи
  mx.clear();

  delay(1000);
}

void loop() {
  // --- ТЕСТ 1: Поочерёдное заполнение каждой матрицы ---
  Serial.println("Тест 1: Поочерёдное заполнение матриц");
  for (uint8_t dev = 0; dev < MAX_DEVICES; dev++) {
    Serial.print("Заполнение матрицы #");
    Serial.println(dev);
    fillDevice(dev, true);
    delay(300);
    fillDevice(dev, false);
    delay(100);
  }

  delay(500);

  // --- ТЕСТ 2: Одновременное мигание всех матриц ---
  Serial.println("Тест 2: Мигание всех матриц одновременно");
  for (int i = 0; i < 3; i++) {
    mx.clear(); // Включаем все пиксели
    for (uint8_t dev = 0; dev < MAX_DEVICES; dev++) {
      fillDevice(dev, true);
    }
    delay(200);

    mx.clear(); // Выключаем все пиксели
    delay(200);
  }

  delay(1000);
}

// --- Вспомогательная функция: заполнить одну матрицу ---
// device — индекс матрицы (0..MAX_DEVICES-1)
// state — true = все светодиоды включены, false = выключены
void fillDevice(uint8_t device, bool state) {
  // Каждая матрица 8x8, проходим по всем 64 светодиодам
  for (uint8_t row = 0; row < 8; row++) {
    for (uint8_t col = 0; col < 8; col++) {
      mx.setPoint(row, col + device * 8, state);
    }
  }
}