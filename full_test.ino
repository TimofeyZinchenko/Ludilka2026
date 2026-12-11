
#include <FastLED.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <DFPlayerMini_Fast.h>

#define PIN_MATRIX_DIN 21
#define PIN_MATRIX_CLK 2
#define PIN_MATRIX_CS 5

#define MAX_DEVICES 10
#define MATRIX_BRIGHTNESS 3

#define PIN_DATA 22
#define NUM_LEDS 92
#define LED_BRIGHTNESS 50
#define MAX_CURRENT 1000

#define PIN_DF_RX 16
#define PIN_DF_TX 17
#define SOUND_VOLUME 12

#define NUM_SENSORS 5
#define MEASURE_TIME 1000
#define MEASURE_INTERVAL 2
#define SHOW_TIME 2500
#define ROUND_PAUSE 10000

MD_MAX72XX mx(
    MD_MAX72XX::FC16_HW,
    PIN_MATRIX_DIN,
    PIN_MATRIX_CLK,
    PIN_MATRIX_CS,
    MAX_DEVICES
);

CRGB leds[NUM_LEDS];

HardwareSerial dfSerial(2);
DFPlayerMini_Fast myDFPlayer;

const int SENSOR_PINS[5] = {
    32, 33, 35, 34, 15
};

const int CALIBRATION[5][8] = {
    {2498, 2000, 1217, 941, 712, 283, 3714, 2955},
    {3570, 2845, 2144, 1366, 1074, 300, 3800, 3713},
    {2600, 1950, 1193, 763, 564, 205, 3700, 2894},
    {3414, 2100, 1406, 1084, 632, 222, 3740, 3657},
    {3680, 2990, 1964, 1300, 696, 251, 3938, 3765}
};

const char* SYMBOLS_RU[8] = {
    "яблоко",
    "вишня",
    "семь",
    "виноград",
    "колокол",
    "клевер",
    "бананы",
    "сливы"
};

const CRGB SYMBOL_COLORS[8] = {
    CRGB::Red,
    CRGB::Crimson,
    CRGB::Gold,
    CRGB::Purple,
    CRGB::Orange,
    CRGB::Green,
    CRGB::Yellow,
    CRGB::Magenta
};

const int TRACK_MAP[8] = {
    4, 1, 8, 5, 7, 2, 3, 6
};

struct Segment {
    int start;
    int end;
};

const Segment REEL_SEGMENTS[5][4] = {
    {{0,3},   {52,59}, {60,67}, {48,51}},
    {{68,75}, {4,8},   {43,47}, {60,67}},
    {{76,83}, {8,12},  {68,75}, {38,43}},
    {{13,17}, {34,38}, {84,91}, {76,83}},
    {{17,33}, {84,91}, {0,0},   {0,0}}
};

const int SEGMENTS_COUNT[5] = {
    4, 4, 4, 4, 2
};

void printCentered(const char* text) {
    uint8_t textBuffer[80];
    uint8_t glyph[8];

    int textWidth = 0;

    while (*text && textWidth < 71) {
        uint8_t w = mx.getChar(*text++, 8, glyph);

        for (int i = 0; i < w; i++) {
            textBuffer[textWidth++] = glyph[i];
        }

        if (*text) {
            textBuffer[textWidth++] = 0;
        }
    }

    int totalCols = mx.getColumnCount();
    int start = (totalCols - textWidth) / 2;

    if (start < 0) start = 0;

    mx.update(MD_MAX72XX::OFF);
    mx.clear();

    for (int x = 0; x < totalCols; x++) {
        int pos = x - start;
        uint8_t value = 0;

        if (pos >= 0 && pos < textWidth) {
            value = textBuffer[pos];
        }

        mx.setColumn(totalCols - 1 - x, value);
    }

    mx.update(MD_MAX72XX::ON);
}

int readSensorAvg(int pin) {
    unsigned long start = millis();

    long sum = 0;
    int count = 0;

    while (millis() - start < MEASURE_TIME) {
        sum += analogRead(pin);
        count++;

        delay(MEASURE_INTERVAL);
    }

    return (sum + count / 2) / count;
}

int getNearestSymbol(int reel, int raw) {
    int bestIdx = 0;
    int minDiff = abs(raw - CALIBRATION[reel][0]);

    for (int i = 1; i < 8; i++) {
        int diff = abs(raw - CALIBRATION[reel][i]);

        if (diff < minDiff) {
            minDiff = diff;
            bestIdx = i;
        }
    }

    return (bestIdx + 2) % 8;
}

void lightReel(int reel, int symbol) {
    FastLED.clear();

    for (int s = 0; s < SEGMENTS_COUNT[reel]; s++) {
        int start = REEL_SEGMENTS[reel][s].start;
        int end = REEL_SEGMENTS[reel][s].end;

        for (int i = start; i <= end; i++) {
            if (i >= 0 && i < NUM_LEDS) {
                leds[i] = SYMBOL_COLORS[symbol];
            }
        }
    }

    FastLED.show();
}

void testReel(int reel) {
    int raw = readSensorAvg(SENSOR_PINS[reel]);
    int symbol = getNearestSymbol(reel, raw);

    int calibrationIdx = (symbol + 6) % 8;
    int reference = CALIBRATION[reel][calibrationIdx];
    int difference = abs(raw - reference);

    char text[16];
    snprintf(text, sizeof(text), "%d: %d", reel + 1, raw);

    printCentered(text);

    lightReel(reel, symbol);

    myDFPlayer.playFolder(1, TRACK_MAP[symbol]);

    Serial.printf(
        "Reel %d | GPIO %d | ADC %d | %s | Ref %d | Diff %d | Track %d\n",
        reel + 1,
        SENSOR_PINS[reel],
        raw,
        SYMBOLS_RU[symbol],
        reference,
        difference,
        TRACK_MAP[symbol]
    );

    delay(SHOW_TIME);

    myDFPlayer.stop();

    FastLED.clear(true);
    mx.clear();

    delay(500);
}

void setup() {
    Serial.begin(115200);

    analogReadResolution(12);

    for (int i = 0; i < NUM_SENSORS; i++) {
        pinMode(SENSOR_PINS[i], INPUT);
    }

    pinMode(PIN_DATA, OUTPUT);
    digitalWrite(PIN_DATA, LOW);

    delay(500);

    FastLED.addLeds<WS2812B, PIN_DATA, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(LED_BRIGHTNESS);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_CURRENT);
    FastLED.clear(true);

    mx.begin();
    mx.control(MD_MAX72XX::INTENSITY, MATRIX_BRIGHTNESS);
    mx.clear();

    dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);

    delay(300);

    myDFPlayer.begin(dfSerial, false);

    delay(500);

    for (int i = 0; i < 3; i++) {
        myDFPlayer.volume(SOUND_VOLUME);
        delay(100);
    }

    printCentered("START");

    delay(1500);

    mx.clear();
}

void loop() {
    for (int reel = 0; reel < NUM_SENSORS; reel++) {
        testReel(reel);
    }

    myDFPlayer.stop();

    FastLED.clear(true);
    mx.clear();

    delay(ROUND_PAUSE);
}


//   "яблоко", "вишня", "семь", "виноград", "колокол", "клевер", "бананы", "сливы"
// 5   2498 2000 1217   941 712 283 3714 2955 
// 4  3570   2845 2144  1366 1074 300 3800 3713
// 3    2600 1950  1193  763 564 205 3700 2894
// 2   3414  2100  1406  1084 632 222 3740 3657
// 1    3680  2990  1964  1300 696  251 3938 3765
