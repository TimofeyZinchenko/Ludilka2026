#include <FastLED.h>
#include <DFPlayerMini_Fast.h>

// ================= ЛЕНТА =================
#define PIN_DATA    22
#define NUM_LEDS    92
#define BRIGHTNESS  100

CRGB leds[NUM_LEDS];

// ================= DFPLAYER =================
#define PIN_DF_RX   17
#define PIN_DF_TX   16
HardwareSerial dfSerial(2);
DFPlayerMini_Fast myDFPlayer;

// ================= СЕГМЕНТЫ =================
struct Segment { int start; int end; };

// Ваши диапазоны (1..92 переведены в 0..91)
const Segment REEL_SEGMENTS[5][4] = {
  { {17, 33}, {84, 91}, {0, 0}, {0, 0} },     // Барабан 1
  { {13, 17}, {34, 38}, {84, 91}, {76, 83} }, // Барабан 2
  { {76, 83}, {8, 12},  {68, 75}, {38, 43} }, // Барабан 3
  { {68, 75}, {4, 8},   {43, 47}, {60, 67} }, // Барабан 4
  { {0, 3},   {52, 59}, {60, 67}, {48, 51} }  // Барабан 5
};

const int SEGMENTS_COUNT[5] = {2, 4, 4, 4, 4}; 

const CRGB REEL_COLORS[5] = {
  CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow, CRGB::Magenta
};

// ================= ТАЙМИНГИ =================
const unsigned long ON_TIME_MS  = 2000; // Сектор горит 2 секунды (музыка играет)
const unsigned long OFF_TIME_MS = 500;  // Пауза перед следующим

// ================= ФУНКЦИИ =================
void lightReel(int reelIndex) {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  int segCount = SEGMENTS_COUNT[reelIndex];
  CRGB color = REEL_COLORS[reelIndex];
  
  for (int s = 0; s < segCount; s++) {
    int start = REEL_SEGMENTS[reelIndex][s].start;
    int end   = REEL_SEGMENTS[reelIndex][s].end;
    
    for (int i = start; i <= end; i++) {
      if (i >= 0 && i < NUM_LEDS) {
        leds[i] = color;
      }
    }
  }
  FastLED.show();
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ТЕСТ: СЕКТОРЫ + МУЗЫКА ===");

  // Инициализация ленты
  FastLED.addLeds<WS2812B, PIN_DATA, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear();
  FastLED.show();

  // Инициализация DFPlayer
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  delay(300);
  myDFPlayer.begin(dfSerial, false);
  delay(500);
  
  // Установка громкости (от 0 до 30)
  for (int i = 0; i < 3; i++) {
    myDFPlayer.volume(25);
    delay(100);
  }
  Serial.println("DFPlayer готов");
}

// ================= LOOP =================
void loop() {
  // Делаем 8 шагов, чтобы проверить все 8 треков
  for (int i = 0; i < 8; i++) {
    
    // Индекс сектора ленты (0..4) - идет по кругу
    int reelIndex = i % 5; 
    
    // Номер трека (1..8)
    int trackNumber = i + 1; 
    
    Serial.printf("Включаем Сектор %d, играет Трек %d\n", reelIndex + 1, trackNumber);
    
    // 1. Включаем свет
    lightReel(reelIndex);
    
    // 2. Включаем музыку (папка 01, трек от 1 до 8)
    myDFPlayer.playFolder(1, trackNumber);
    
    // 3. Ждем
    delay(ON_TIME_MS);
    
    // 4. Выключаем свет и глушим музыку (чтобы не накладывалась на паузу)
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
    myDFPlayer.stop();
    
    delay(OFF_TIME_MS);
  }
  
  Serial.println("--- Круг завершен, начинаем заново ---");
}