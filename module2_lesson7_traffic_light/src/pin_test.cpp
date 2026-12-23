#include <Arduino.h>

// Тест пінів світлофора: по черзі вмикає GPIO 4, 5, 6 на 2 с,
// потім усі три разом на 2 с, і пише в Serial, що зараз увімкнено.
// Прошивка: pio run -e pin-test -t upload

const uint8_t PINS[] = {4, 5, 6};
const char *const NAMES[] = {"червоний", "жовтий", "зелений"};
const size_t PIN_COUNT = sizeof(PINS) / sizeof(PINS[0]);
const uint32_t STEP_MS = 2000;

void allOff() {
    for (size_t i = 0; i < PIN_COUNT; i++) {
        digitalWrite(PINS[i], LOW);
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    for (size_t i = 0; i < PIN_COUNT; i++) {
        pinMode(PINS[i], OUTPUT);
    }
    allOff();
    Serial.println();
    Serial.println("=== Тест пінів світлофора ===");
}

void loop() {
    for (size_t i = 0; i < PIN_COUNT; i++) {
        allOff();
        digitalWrite(PINS[i], HIGH);
        Serial.printf("GPIO %u увімкнено: має світити %s\n", PINS[i], NAMES[i]);
        delay(STEP_MS);
    }
    for (size_t i = 0; i < PIN_COUNT; i++) {
        digitalWrite(PINS[i], HIGH);
    }
    Serial.println("Усі три увімкнено");
    delay(STEP_MS);
    allOff();
    Serial.println("Усі вимкнено");
    delay(STEP_MS / 2);
}
