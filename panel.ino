#include <MD_MAX72xx.h>
#include <SPI.h>

// --- Пины (как в вашем последнем рабочем скетче) ---
#define PIN_DATA  13
#define PIN_CLK   25
#define PIN_CS    14

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 10

// Если снова увидите зеркальный текст (как вы просили в прошлый раз) — поставьте true
#define FLIP_HORIZONTAL true

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, PIN_DATA, PIN_CLK, PIN_CS, MAX_DEVICES);

// --- Шрифт 5x7 для кириллицы ---
// 5 байт на символ, по байту на столбец. bit0 = верхняя строка, bit6 = нижняя.
// Такой формат совпадает с тем, что рисует setPoint(row, col), поэтому буквы
// будут "правильной" стороной (если увидите их вверх ногами — см. примечание ниже).
const uint8_t G_SPACE[5] = {0x00, 0x00, 0x00, 0x00, 0x00};

const uint8_t G_YA   [5] = {0x46, 0x29, 0x19, 0x09, 0x7F}; // Я
const uint8_t G_PE   [5] = {0x7F, 0x01, 0x01, 0x01, 0x7F}; // П
const uint8_t G_O    [5] = {0x3E, 0x41, 0x41, 0x41, 0x3E}; // О
const uint8_t G_EM   [5] = {0x7F, 0x02, 0x0C, 0x02, 0x7F}; // М
const uint8_t G_YER  [5] = {0x7F, 0x00, 0x18, 0x10, 0x7F}; // Ы
const uint8_t G_EL   [5] = {0x78, 0x06, 0x01, 0x01, 0x7F}; // Л
const uint8_t G_ES   [5] = {0x3E, 0x41, 0x41, 0x41, 0x63}; // С

// Фраза "Я ПОМЫЛСЯ"
const uint8_t* const TEXT[] = {
  G_YA, G_SPACE, G_PE, G_O, G_EM, G_YER, G_EL, G_ES, G_YA
};
const int TEXT_LEN = sizeof(TEXT) / sizeof(TEXT[0]);

void drawPhrase() {
  mx.clear();
  const int totalCols = mx.getColumnCount();       // 80 для 10 матриц
  const int charWidth = 6;                          // 5 px буква + 1 px пробел
  const int textWidth = TEXT_LEN * charWidth;       // 9*6 = 54
  const int offset = (totalCols - textWidth) / 2;   // центрирование

  for (int i = 0; i < TEXT_LEN; i++) {
    for (int c = 0; c < 5; c++) {
      int logicalCol = offset + i * charWidth + c;
      int drawCol = FLIP_HORIZONTAL ? (totalCols - 1 - logicalCol) : logicalCol;
      if (drawCol >= 0 && drawCol < totalCols) {
        mx.setColumn(drawCol, TEXT[i][c]);
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 8);
  mx.clear();
  Serial.println("Готово. Введите 'r' + Enter — покажу 'Я ПОМЫЛСЯ' на 3 секунды.");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') {
      Serial.println("Показываю: Я ПОМЫЛСЯ");
      drawPhrase();
      delay(3000);
      mx.clear();
      Serial.println("Выключил. Введите 'r' снова.");
    }
  }
}