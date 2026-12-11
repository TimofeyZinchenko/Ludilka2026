
#include <Arduino.h>
#include <FastLED.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <driver/gpio.h>

#define PIN_MATRIX_DIN 21
#define PIN_MATRIX_CLK 2
#define PIN_MATRIX_CS 5
#define MAX_DEVICES 10
#define MATRIX_BRIGHTNESS 3

#define PIN_DATA 22
#define NUM_LEDS 92
#define LED_BRIGHTNESS 50
#define MAX_CURRENT 1000

#define PIN_MOTOR_RELAY 23
#define NUM_REELS 5
#define STAGE_TIME 5000

const int MAG_PINS[NUM_REELS] = {
    13, 14, 27, 26, 25
};

const int SENSOR_PINS[NUM_REELS] = {
    32, 33, 35, 34, 15
};

MD_MAX72XX mx(
    MD_MAX72XX::FC16_HW,
    PIN_MATRIX_DIN,
    PIN_MATRIX_CLK,
    PIN_MATRIX_CS,
    MAX_DEVICES
);

CRGB leds[NUM_LEDS];

void initRelay(int pin) {
    gpio_num_t gpio = (gpio_num_t)pin;

    gpio_set_level(gpio, HIGH);
    gpio_set_direction(gpio, GPIO_MODE_OUTPUT);
    gpio_set_level(gpio, HIGH);
}

void allRelaysOff() {
    gpio_set_level((gpio_num_t)PIN_MOTOR_RELAY, HIGH);

    for (int i = 0; i < NUM_REELS; i++) {
        gpio_set_level((gpio_num_t)MAG_PINS[i], HIGH);
    }
}

void printCentered(const char* text) {
    uint8_t textBuffer[80] = {0};
    uint8_t glyph[8] = {0};

    int textWidth = 0;
    int totalCols = mx.getColumnCount();

    while (*text && textWidth < 71) {
        uint8_t w = mx.getChar(*text++, 8, glyph);

        for (int i = 0; i < w; i++) {
            textBuffer[textWidth++] = glyph[i];
        }

        if (*text) {
            textBuffer[textWidth++] = 0;
        }
    }

    int start = (totalCols - textWidth) / 2;

    if (start < 0) {
        start = 0;
    }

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

    mx.update();
    mx.update(MD_MAX72XX::ON);
}

void showStage(const char* text) {
    allRelaysOff();

    Serial.println(text);
    printCentered(text);
}

void setup() {
    initRelay(PIN_MOTOR_RELAY);

    for (int i = 0; i < NUM_REELS; i++) {
        initRelay(MAG_PINS[i]);
    }

    allRelaysOff();

    Serial.begin(115200);

    delay(1000);

    if (!mx.begin()) {
        Serial.println("MATRIX INIT ERROR");

        while (true) {
            allRelaysOff();
            delay(100);
        }
    }

    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
    mx.control(MD_MAX72XX::INTENSITY, MATRIX_BRIGHTNESS);
    mx.clear();

    showStage("1 MATRIX");
    delay(STAGE_TIME);

    showStage("2 RELAYS");
    allRelaysOff();
    delay(STAGE_TIME);

    showStage("3 ADC");

    analogReadResolution(12);

    for (int i = 0; i < NUM_REELS; i++) {
        pinMode(SENSOR_PINS[i], INPUT);
    }

    unsigned long start = millis();

    while (millis() - start < STAGE_TIME) {
        for (int i = 0; i < NUM_REELS; i++) {
            analogRead(SENSOR_PINS[i]);
        }

        allRelaysOff();
        delay(1);
    }

    showStage("4 LED INIT");

    pinMode(PIN_DATA, OUTPUT);
    digitalWrite(PIN_DATA, LOW);

    FastLED.addLeds<WS2812B, PIN_DATA, GRB>(
        leds,
        NUM_LEDS
    );

    FastLED.setBrightness(LED_BRIGHTNESS);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_CURRENT);
    FastLED.clear();

    delay(STAGE_TIME);

    showStage("5 LED CLEAR");

    FastLED.clear(true);

    delay(STAGE_TIME);

    showStage("6 LED BLUE");

    FastLED.clear();

    for (int i = 0; i < 20; i++) {
        leds[i] = CRGB::Blue;
    }

    FastLED.show();

    delay(STAGE_TIME);

    FastLED.clear(true);

    showStage("7 LED OFF");

    delay(STAGE_TIME);

    showStage("8 FINAL");

    delay(STAGE_TIME);
}

void loop() {
    allRelaysOff();

    printCentered("1234567890");
    delay(3000);

    allRelaysOff();

    printCentered("HELLO");
    delay(3000);

    allRelaysOff();

    printCentered("TEST");
    delay(3000);
}
