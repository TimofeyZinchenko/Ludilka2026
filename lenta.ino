#include <FastLED.h>

#define PIN_DATA 22
#define NUM_LEDS 92
#define BRIGHTNESS 50
#define MAX_CURRENT 1000

CRGB leds[NUM_LEDS];

void setup() {
    pinMode(PIN_DATA, OUTPUT);
    digitalWrite(PIN_DATA, LOW);
    delay(500);

    FastLED.addLeds<WS2812B, PIN_DATA, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_CURRENT);

    FastLED.clear(true);
    delay(2000);
}

void loop() {
    fill_solid(leds, NUM_LEDS, CRGB::Red);
    FastLED.show();
    delay(2000);

    fill_solid(leds, NUM_LEDS, CRGB::Green);
    FastLED.show();
    delay(2000);

    fill_solid(leds, NUM_LEDS, CRGB::Blue);
    FastLED.show();
    delay(2000);

    FastLED.clear(true);
    delay(2000);

    for (int i = 0; i < NUM_LEDS; i++) {
        FastLED.clear();
        leds[i] = CRGB::Red;
        FastLED.show();
        delay(100);
    }

    FastLED.clear(true);
    delay(3000);
}