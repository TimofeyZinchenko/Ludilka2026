#include <Arduino.h>
#include <FastLED.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <DFPlayerMini_Fast.h>
#include <ESP32Servo.h>
#include <driver/gpio.h>
#include <esp_timer.h>
#include <atomic>

#define NUM_REELS 5

#define PIN_COIN 19
#define PIN_HALL 4
#define PIN_MOTOR_RELAY 23

#define HALL_PRESSED 2200
#define HALL_RELEASED 2000

#define PIN_MATRIX_DIN 21
#define PIN_MATRIX_CLK 2
#define PIN_MATRIX_CS 5

#define MAX_DEVICES 10
#define MATRIX_BRIGHTNESS 3
#define MATRIX_CLEAR_PAUSE 100

#define PIN_DATA 22
#define NUM_LEDS 92
#define LED_BRIGHTNESS 50
#define MAX_CURRENT 1000

#define WAVE_PERIOD 1600
#define WAVE_FRAME_TIME 35
#define COLOR_CHANGE_TIME 400

#define PIN_DF_RX 16
#define PIN_DF_TX 17
#define SOUND_VOLUME 30

#define PIN_SERVO 18
#define SERVO_HOME 0
#define SERVO_DISPENSE 180
#define SERVO_DELAY 700
#define PAYOUT_COUNT 2

#define MOTOR_TIME 10000
#define MAGNET_INTERVAL 200
#define MAGNET_TIME 15000
#define AFTER_MAGNETS 2000

#define MOTOR_TIMEOUT 11000
#define MAGNET_TIMEOUT 15500
#define MAX_ACTIVE_MAGNETS 5

#define MEASURE_TIME 1000
#define MEASURE_INTERVAL 2

#define RESULT_TIME 2500
#define RESULT_PAUSE 500
#define FINAL_RESULT_TIME 5000

#define CLEAR_REPEATS 3
#define CLEAR_INTERVAL 100
#define RECOVERY_CLEAR_INTERVAL 30

#define EVENT_FOLDER 3
#define LOSE_TRACK 1
#define WIN_TRACK 2
#define COIN_TRACK 3
#define SPIN_TRACK 4

const int SENSOR_PINS[NUM_REELS] = {
    32, 33, 35, 34, 15
};

const int MAG_PINS[NUM_REELS] = {
    13, 14, 27, 26, 25
};

const int RELAY_PINS[6] = {
    13, 14, 27, 26, 25, 23
};

const int REEL_NUMBERS[NUM_REELS] = {
    5, 4, 3, 2, 1
};

const int CALIBRATION[5][8] = {
    {2498, 2000, 1217, 941, 712, 283, 3714, 2955},
    {3570, 2845, 2144, 1366, 1074, 300, 3800, 3713},
    {2600, 1950, 1193, 763, 564, 205, 3700, 2894},
    {3414, 2100, 1406, 1084, 632, 222, 3740, 3657},
    {3680, 2990, 1964, 1300, 696, 251, 3938, 3765}
};

const char* SYMBOLS_RU[8] = {
    "ЯБЛОКО",
    "ВИШНЯ",
    "СЕМЬ",
    "ВИНОГРАД",
    "КОЛОКОЛ",
    "КЛЕВЕР",
    "БАНАНЫ",
    "СЛИВЫ"
};

const CRGB SYMBOL_COLORS[8] = {
    CRGB::Green,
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

struct VerticalStrip {
    int first;
    bool topToBottom;
};

const VerticalStrip VERTICAL_STRIPS[6] = {
    {22, true},
    {52, false},
    {60, true},
    {68, false},
    {76, true},
    {84, false}
};

uint8_t ledY[NUM_LEDS];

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

Servo myServo;

esp_timer_handle_t relayTimers[6] = {};
std::atomic<bool> relayFault(false);

int rawValues[NUM_REELS];
int results[NUM_REELS];

uint8_t textBuffer[512];
int textWidth = 0;

const uint8_t RUSSIAN_FONT[33][8] = {
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11,0x00},
    {0x1F,0x10,0x10,0x1E,0x11,0x11,0x1E,0x00},
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E,0x00},
    {0x1F,0x10,0x10,0x10,0x10,0x10,0x10,0x00},
    {0x06,0x09,0x09,0x09,0x11,0x1F,0x11,0x00},
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F,0x00},
    {0x0A,0x00,0x1F,0x10,0x1E,0x10,0x1F,0x00},
    {0x15,0x15,0x0E,0x04,0x0E,0x15,0x15,0x00},
    {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E,0x00},
    {0x11,0x13,0x15,0x15,0x19,0x11,0x11,0x00},
    {0x0A,0x00,0x11,0x13,0x15,0x19,0x11,0x00},
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11,0x00},
    {0x07,0x09,0x09,0x09,0x11,0x11,0x11,0x00},
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11,0x00},
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11,0x00},
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E,0x00},
    {0x1F,0x11,0x11,0x11,0x11,0x11,0x11,0x00},
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10,0x00},
    {0x0F,0x10,0x10,0x10,0x10,0x10,0x0F,0x00},
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04,0x00},
    {0x11,0x11,0x0A,0x04,0x04,0x08,0x10,0x00},
    {0x04,0x0E,0x15,0x15,0x15,0x0E,0x04,0x04},
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11,0x00},
    {0x11,0x11,0x11,0x11,0x11,0x1F,0x01,0x01},
    {0x11,0x11,0x11,0x0F,0x01,0x01,0x01,0x00},
    {0x15,0x15,0x15,0x15,0x15,0x15,0x1F,0x00},
    {0x15,0x15,0x15,0x15,0x15,0x1F,0x01,0x01},
    {0x18,0x08,0x08,0x0E,0x09,0x09,0x0E,0x00},
    {0x11,0x11,0x11,0x1D,0x15,0x15,0x1D,0x00},
    {0x10,0x10,0x10,0x1E,0x11,0x11,0x1E,0x00},
    {0x0E,0x11,0x01,0x07,0x01,0x11,0x0E,0x00},
    {0x12,0x15,0x15,0x1D,0x15,0x15,0x12,0x00},
    {0x0F,0x11,0x11,0x0F,0x05,0x09,0x11,0x00}
};

void initRelay(int pin) {
    gpio_num_t gpio = (gpio_num_t)pin;

    gpio_set_level(gpio, HIGH);
    gpio_set_direction(gpio, GPIO_MODE_OUTPUT);
    gpio_set_level(gpio, HIGH);
}

void allRelaysOff() {
    for (int i = 0; i < 6; i++) {
        gpio_set_level((gpio_num_t)RELAY_PINS[i], HIGH);
    }
}

void relayTimeoutCallback(void* arg) {
    relayFault.store(true);
    allRelaysOff();
}

bool initRelayTimers() {
    for (int i = 0; i < 6; i++) {
        esp_timer_create_args_t args = {};

        args.callback = relayTimeoutCallback;
        args.name = "relay_guard";

        if (esp_timer_create(&args, &relayTimers[i]) != ESP_OK) {
            return false;
        }
    }

    return true;
}

void relayOff(int index) {
    gpio_set_level((gpio_num_t)RELAY_PINS[index], HIGH);

    if (relayTimers[index] != nullptr) {
        esp_timer_stop(relayTimers[index]);
    }
}

void stopAllRelays() {
    allRelaysOff();

    for (int i = 0; i < 6; i++) {
        if (relayTimers[i] != nullptr) {
            esp_timer_stop(relayTimers[i]);
        }
    }
}

bool relayOn(int index, unsigned long timeout) {
    if (relayFault.load()) {
        allRelaysOff();
        return false;
    }

    relayOff(index);

    if (esp_timer_start_once(
        relayTimers[index],
        (uint64_t)timeout * 1000ULL
    ) != ESP_OK) {
        relayFault.store(true);
        allRelaysOff();
        return false;
    }

    gpio_set_level((gpio_num_t)RELAY_PINS[index], LOW);

    if (relayFault.load()) {
        allRelaysOff();
        return false;
    }

    return true;
}

uint16_t nextCodePoint(const char*& p) {
    uint8_t c = (uint8_t)*p++;

    if (c < 0x80) return c;

    if ((c & 0xE0) == 0xC0 && *p) {
        uint8_t c2 = (uint8_t)*p++;

        return ((c & 0x1F) << 6) | (c2 & 0x3F);
    }

    return '?';
}

int russianIndex(uint16_t c) {
    if (c >= 0x0430 && c <= 0x044F) c -= 0x20;
    if (c == 0x0451) c = 0x0401;
    if (c >= 0x0410 && c <= 0x0415) return c - 0x0410;
    if (c == 0x0401) return 6;
    if (c >= 0x0416 && c <= 0x042F) return c - 0x0416 + 7;

    return -1;
}

uint8_t getGlyph(uint16_t c, uint8_t* buf) {
    int index = russianIndex(c);

    if (index >= 0) {
        for (int x = 0; x < 5; x++) {
            uint8_t column = 0;

            for (int y = 0; y < 8; y++) {
                if (RUSSIAN_FONT[index][y] & (1U << (4 - x))) {
                    column |= (1U << y);
                }
            }

            buf[x] = column;
        }

        return 5;
    }

    uint8_t w = mx.getChar(c, 8, buf);

    if (w == 0) w = mx.getChar('?', 8, buf);

    return w;
}

void makeText(const char* text) {
    textWidth = 0;

    const char* p = text;
    uint8_t glyph[8];

    while (*p && textWidth < 503) {
        uint16_t c = nextCodePoint(p);
        uint8_t w = getGlyph(c, glyph);

        for (int i = 0; i < w; i++) {
            textBuffer[textWidth++] = glyph[i];
        }

        if (*p) {
            textBuffer[textWidth++] = 0;
        }
    }
}

void writeMatrixRegister(uint8_t reg, uint8_t value) {
    digitalWrite(PIN_MATRIX_CLK, LOW);
    digitalWrite(PIN_MATRIX_CS, LOW);

    for (int i = 0; i < MAX_DEVICES; i++) {
        shiftOut(
            PIN_MATRIX_DIN,
            PIN_MATRIX_CLK,
            MSBFIRST,
            reg
        );

        shiftOut(
            PIN_MATRIX_DIN,
            PIN_MATRIX_CLK,
            MSBFIRST,
            value
        );
    }

    digitalWrite(PIN_MATRIX_CS, HIGH);
}

void restoreMatrixSettings() {
    writeMatrixRegister(0x0F, 0x00);
    writeMatrixRegister(0x0C, 0x00);
    writeMatrixRegister(0x09, 0x00);
    writeMatrixRegister(0x0B, 0x07);
    writeMatrixRegister(0x0A, MATRIX_BRIGHTNESS);

    mx.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::ON);
    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
    mx.control(MD_MAX72XX::DECODE, MD_MAX72XX::OFF);
    mx.control(MD_MAX72XX::SCANLIMIT, 7);
    mx.control(MD_MAX72XX::INTENSITY, MATRIX_BRIGHTNESS);
    mx.control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
}

void clearMatrix() {
    mx.update(MD_MAX72XX::OFF);

    mx.clear();
    mx.update();

    mx.update(MD_MAX72XX::ON);

    for (uint8_t reg = 1; reg <= 8; reg++) {
        writeMatrixRegister(reg, 0);
    }
}

void blankMatrix() {
    restoreMatrixSettings();

    clearMatrix();

    writeMatrixRegister(0x0C, 0x00);
}

void printCentered(const char* text) {
    makeText(text);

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

    mx.update();
    mx.update(MD_MAX72XX::ON);
}

void showMatrix(const char* text) {
    restoreMatrixSettings();

    clearMatrix();

    delay(MATRIX_CLEAR_PAUSE);

    printCentered(text);

    mx.control(
        MD_MAX72XX::SHUTDOWN,
        MD_MAX72XX::OFF
    );

    writeMatrixRegister(0x0C, 0x01);

    mx.update();
}

void clearLEDs() {
    FastLED.clear(true);
}

void recoverDisplays() {
    for (int i = 0; i < CLEAR_REPEATS; i++) {
        blankMatrix();

        clearLEDs();

        delay(RECOVERY_CLEAR_INTERVAL);
    }
}

void stopSound() {
    myDFPlayer.stopRepeat();

    delay(40);

    myDFPlayer.stop();
}

void playSound(int folder, int track) {
    myDFPlayer.volume(SOUND_VOLUME);

    delay(40);

    myDFPlayer.playFolder(folder, track);
}

void clearEverything() {
    stopSound();

    for (int i = 0; i < CLEAR_REPEATS; i++) {
        blankMatrix();

        clearLEDs();

        delay(CLEAR_INTERVAL);
    }
}

void initWaveMap() {
    for (int i = 0; i <= 21; i++) {
        ledY[i] = 0;
    }

    for (int i = 30; i <= 51; i++) {
        ledY[i] = 9;
    }

    for (int s = 0; s < 6; s++) {
        for (int j = 0; j < 8; j++) {
            int index = VERTICAL_STRIPS[s].first + j;

            ledY[index] =
                VERTICAL_STRIPS[s].topToBottom
                ? j + 1
                : 8 - j;
        }
    }
}

void showSpinWave(unsigned long elapsed) {
    int center = (int)(
        (elapsed % WAVE_PERIOD) * 224UL / WAVE_PERIOD
    ) - 32;

    for (int i = 0; i < NUM_LEDS; i++) {
        int distance = abs((int)ledY[i] * 16 - center);

        int level = 255 - distance * 5;

        if (level < 0) level = 0;

        unsigned long phase = elapsed + ledY[i] * 100UL;

        int colorIndex = (phase / COLOR_CHANGE_TIME) % 8;
        int nextColor = (colorIndex + 1) % 8;

        uint8_t amount =
            (phase % COLOR_CHANGE_TIME) * 255UL /
            COLOR_CHANGE_TIME;

        CRGB color = blend(
            SYMBOL_COLORS[colorIndex],
            SYMBOL_COLORS[nextColor],
            amount
        );

        color.nscale8((uint8_t)level);

        leds[i] = color;
    }

    FastLED.show();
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

    return bestIdx;
}

void readAllSensors() {
    for (int i = 0; i < NUM_REELS; i++) {
        rawValues[i] = readSensorAvg(SENSOR_PINS[i]);

        results[i] = getNearestSymbol(i, rawValues[i]);

        int reference = CALIBRATION[i][results[i]];

        Serial.printf(
            "Reel %d | GPIO %d | ADC %d | %s | Ref %d | Diff %d\n",
            REEL_NUMBERS[i],
            SENSOR_PINS[i],
            rawValues[i],
            SYMBOLS_RU[results[i]],
            reference,
            abs(rawValues[i] - reference)
        );
    }
}

void waitForCoin() {
    Serial.println("WAITING FOR COIN");

    while (digitalRead(PIN_COIN) == HIGH) {
        delay(5);
    }

    while (digitalRead(PIN_COIN) == LOW) {
        delay(5);
    }

    Serial.println("COIN ACCEPTED");

    playSound(EVENT_FOLDER, COIN_TRACK);
}

void waitForLever() {
    showMatrix("ПОТЯНИ РЫЧАГ");

    while (analogRead(PIN_HALL) <= HALL_PRESSED) {
        delay(5);
    }

    while (analogRead(PIN_HALL) >= HALL_RELEASED) {
        delay(5);
    }

    Serial.println("LEVER RELEASED");
}

bool runMotor() {
    showMatrix("УДАЧИ");

    delay(500);

    blankMatrix();

    clearLEDs();

    stopSound();

    delay(100);

    playSound(EVENT_FOLDER, SPIN_TRACK);

    if (!relayOn(5, MOTOR_TIMEOUT)) {
        stopAllRelays();
        return false;
    }

    unsigned long start = millis();

    unsigned long lastFrame = start - WAVE_FRAME_TIME;

    unsigned long lastAudioCheck = start;

    bool backgroundStarted = false;

    int stoppedChecks = 0;

    while (millis() - start < MOTOR_TIME) {
        if (relayFault.load()) {
            stopAllRelays();
            return false;
        }

        unsigned long now = millis();

        if (now - lastFrame >= WAVE_FRAME_TIME) {
            lastFrame = now;

            showSpinWave(now - start);
        }

        if (
            !backgroundStarted &&
            now - start >= 800 &&
            now - start < MOTOR_TIME - 500 &&
            now - lastAudioCheck >= 250
        ) {
            lastAudioCheck = now;

            if (!myDFPlayer.isPlaying()) {
                stoppedChecks++;
            } else {
                stoppedChecks = 0;
            }

            if (stoppedChecks >= 2) {
                playSound(2, 1);

                delay(100);

                myDFPlayer.startRepeat();

                backgroundStarted = true;
            }
        }

        delay(1);
    }

    relayOff(5);

    stopSound();

    clearLEDs();

    delay(100);

    return !relayFault.load();
}

bool runMagnets() {
    bool active[NUM_REELS] = {false};

    unsigned long onTime[NUM_REELS] = {0};

    unsigned long lastStart = 0;

    int nextMagnet = 0;
    int activeCount = 0;

    while (nextMagnet < NUM_REELS || activeCount > 0) {
        if (relayFault.load()) {
            stopAllRelays();
            return false;
        }

        unsigned long now = millis();

        for (int i = 0; i < NUM_REELS; i++) {
            if (active[i] && now - onTime[i] >= MAGNET_TIME) {
                relayOff(i);

                active[i] = false;

                activeCount--;

                Serial.printf(
                    "MAGNET GPIO %d OFF\n",
                    MAG_PINS[i]
                );
            }
        }

        if (
            nextMagnet < NUM_REELS &&
            (nextMagnet == 0 || now - lastStart >= MAGNET_INTERVAL) &&
            activeCount < MAX_ACTIVE_MAGNETS
        ) {
            if (!relayOn(nextMagnet, MAGNET_TIMEOUT)) {
                stopAllRelays();
                return false;
            }

            onTime[nextMagnet] = millis();

            lastStart = onTime[nextMagnet];

            active[nextMagnet] = true;

            Serial.printf(
                "MAGNET GPIO %d ON\n",
                MAG_PINS[nextMagnet]
            );

            activeCount++;

            nextMagnet++;
        }

        delay(1);
    }

    stopAllRelays();

    return !relayFault.load();
}

void showResults() {
    for (int reel = 0; reel < NUM_REELS; reel++) {
        int raw = rawValues[reel];

        int symbol = results[reel];

        int reference = CALIBRATION[reel][symbol];

        showMatrix(SYMBOLS_RU[symbol]);

        lightReel(reel, symbol);

        playSound(1, TRACK_MAP[symbol]);

        Serial.printf(
            "Reel %d | GPIO %d | ADC %d | %s | Ref %d | Diff %d | Track %d\n",
            REEL_NUMBERS[reel],
            SENSOR_PINS[reel],
            raw,
            SYMBOLS_RU[symbol],
            reference,
            abs(raw - reference),
            TRACK_MAP[symbol]
        );

        delay(RESULT_TIME);

        myDFPlayer.stop();

        clearLEDs();

        blankMatrix();

        delay(RESULT_PAUSE);
    }

    recoverDisplays();
}

bool checkWin() {
    for (int i = 0; i < NUM_REELS - 2; i++) {
        if (
            results[i] == results[i + 1] &&
            results[i] == results[i + 2]
        ) {
            return true;
        }
    }

    return false;
}

void payout() {
    for (int i = 0; i < PAYOUT_COUNT; i++) {
        myServo.write(SERVO_DISPENSE);

        delay(SERVO_DELAY);

        myServo.write(SERVO_HOME);

        delay(SERVO_DELAY);
    }
}

void showFinalResult() {
    if (checkWin()) {
        showMatrix("ПОБЕДА");

        playSound(EVENT_FOLDER, WIN_TRACK);

        Serial.println("WIN");

        payout();

        delay(500);

        showMatrix("ПОБЕДА");
    } else {
        showMatrix("ПОРАЖЕНИЕ");

        playSound(EVENT_FOLDER, LOSE_TRACK);

        Serial.println("LOSE");
    }

    delay(FINAL_RESULT_TIME);

    clearEverything();
}

void errorStop() {
    stopAllRelays();

    delay(AFTER_MAGNETS);

    clearEverything();

    showMatrix("ОШИБКА");

    Serial.println("RELAY SAFETY STOP");

    while (true) {
        allRelaysOff();

        delay(100);
    }
}

void setup() {
    for (int i = 0; i < 6; i++) {
        initRelay(RELAY_PINS[i]);
    }

    allRelaysOff();

    Serial.begin(115200);

    delay(1000);

    if (!initRelayTimers()) {
        Serial.println("TIMER INIT ERROR");

        while (true) {
            allRelaysOff();

            delay(100);
        }
    }

    if (!mx.begin()) {
        Serial.println("MATRIX INIT ERROR");

        while (true) {
            allRelaysOff();

            delay(100);
        }
    }

    restoreMatrixSettings();

    blankMatrix();

    pinMode(PIN_COIN, INPUT_PULLDOWN);

    pinMode(PIN_HALL, INPUT);

    analogReadResolution(12);

    for (int i = 0; i < NUM_REELS; i++) {
        pinMode(SENSOR_PINS[i], INPUT);
    }

    delay(500);

    pinMode(PIN_DATA, OUTPUT);

    digitalWrite(PIN_DATA, LOW);

    FastLED.addLeds<WS2812B, PIN_DATA, GRB>(
        leds,
        NUM_LEDS
    );

    FastLED.setBrightness(LED_BRIGHTNESS);

    FastLED.setMaxPowerInVoltsAndMilliamps(
        5,
        MAX_CURRENT
    );

    clearLEDs();

    initWaveMap();

    dfSerial.begin(
        9600,
        SERIAL_8N1,
        PIN_DF_RX,
        PIN_DF_TX
    );

    delay(300);

    myDFPlayer.begin(dfSerial, false);

    delay(500);

    for (int i = 0; i < 3; i++) {
        myDFPlayer.volume(SOUND_VOLUME);

        delay(100);
    }

    stopSound();

    myServo.setPeriodHertz(50);

    myServo.attach(PIN_SERVO);

    if (!myServo.attached()) {
        errorStop();
    }

    myServo.write(SERVO_HOME);

    delay(SERVO_DELAY);

    allRelaysOff();

    showMatrix("ГОТОВО");

    delay(1500);

    clearEverything();
}

void loop() {
    stopAllRelays();

    if (relayFault.load()) {
        errorStop();
    }

    waitForCoin();

    waitForLever();

    if (!runMotor()) {
        errorStop();
    }

    if (!runMagnets()) {
        errorStop();
    }

    stopAllRelays();

    Serial.println("WAITING FOR TRANSIENTS");

    delay(AFTER_MAGNETS);

    if (relayFault.load()) {
        errorStop();
    }

    recoverDisplays();

    readAllSensors();

    showResults();

    showFinalResult();

    delay(1000);
}