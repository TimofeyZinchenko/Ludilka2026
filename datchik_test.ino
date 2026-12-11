#include <Arduino.h>

const int NUM_SENSORS = 5;
const int NUM_SAMPLES = 20;

const int SENSOR_PINS[NUM_SENSORS] = {
    32, 33, 35, 34, 15
};

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);

    for (int i = 0; i < NUM_SENSORS; i++) {
        pinMode(SENSOR_PINS[i], INPUT);
    }

    delay(500);

    Serial.println("=== OPTO SENSOR TEST ===");
}

void loop() {
    long sum[NUM_SENSORS] = {0};
    int minVal[NUM_SENSORS] = {4095, 4095, 4095, 4095, 4095};
    int maxVal[NUM_SENSORS] = {0};

    for (int j = 0; j < NUM_SAMPLES; j++) {
        for (int i = 0; i < NUM_SENSORS; i++) {
            int val = analogRead(SENSOR_PINS[i]);

            sum[i] += val;

            if (val < minVal[i]) minVal[i] = val;
            if (val > maxVal[i]) maxVal[i] = val;
        }

        delay(2);
    }

    for (int i = 0; i < NUM_SENSORS; i++) {
        Serial.printf(
            "Reel %d | GPIO %2d | Avg: %4d | Min: %4d | Max: %4d | Spread: %3d\n",
            i + 1,
            SENSOR_PINS[i],
            (int)(sum[i] / NUM_SAMPLES),
            minVal[i],
            maxVal[i],
            maxVal[i] - minVal[i]
        );
    }

    Serial.println("----------------------------------------------");

    delay(300);

    // 32 3850 3600 3300 3100 2800 2300 2000 1700
    // 33 3930 3860 3800 3400 
    // 35 3850 3760 2990 2500
    // 34 3900 3840 3650 2640
    // 15 4050 3890 3830 2818
}