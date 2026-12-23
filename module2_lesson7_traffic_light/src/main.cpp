#include <Arduino.h>

// Домашнє завдання: світлофор за ПДР України (ESP32-S3, Arduino Framework).
//
//   Червоний : GPIO 4 -> 220 Ом -> LED -> GND
//   Жовтий   : GPIO 5 -> 220 Ом -> LED -> GND
//   Зелений  : GPIO 6 -> 220 Ом -> LED -> GND
//   Кнопка   : BOOT (GPIO 0), коротке натискання перемикає режим:
//              звичайний цикл <-> жовтий миготливий (нерегульоване перехрестя)
//
// Звичайний цикл:
//   Зелений -> Зелений миготливий -> Жовтий -> Червоний -> Червоний + Жовтий -> Зелений ...
//
// Команди в Serial Monitor (115200):
//   n - звичайний цикл, y - жовтий миготливий, h - довідка
//
// У loop() немає delay(): автомат перевіряє millis(), тому кнопка
// і Serial реагують одразу, у будь-якому стані.

#define RED_OUT 4
#define YELLOW_OUT 5
#define GREEN_OUT 6
#define BUTTON_IN 0

// Тривалість станів, мс.
const uint32_t GREEN_MS = 10000;
const uint32_t GREEN_BLINK_MS = 3000;      // 3 мигання
const uint32_t YELLOW_MS = 3000;
const uint32_t RED_MS = 10000;
const uint32_t RED_YELLOW_MS = 2000;
const uint32_t BLINK_HALF_PERIOD_MS = 500; // 1 Гц: 0.5 с світить, 0.5 с ні

const uint32_t DEBOUNCE_MS = 30;

enum State {
    STATE_GREEN,
    STATE_GREEN_BLINK,
    STATE_YELLOW,
    STATE_RED,
    STATE_RED_YELLOW,
    STATE_YELLOW_BLINK,  // особливий випадок, з нього цикл не йде далі сам
    STATE_COUNT
};

const char *const STATE_NAMES[STATE_COUNT] = {
    "Зелений: рух дозволено",
    "Зелений миготливий: скоро заборона",
    "Жовтий: рух заборонено, зміна сигналів",
    "Червоний: рух заборонено",
    "Червоний + Жовтий: скоро зелений, рух заборонено",
    "Жовтий миготливий: нерегульоване перехрестя",
};

State currentState = STATE_GREEN;
uint32_t stateStartMs = 0;

void setLights(bool red, bool yellow, bool green) {
    digitalWrite(RED_OUT, red ? HIGH : LOW);
    digitalWrite(YELLOW_OUT, yellow ? HIGH : LOW);
    digitalWrite(GREEN_OUT, green ? HIGH : LOW);
}

void enterState(State state) {
    currentState = state;
    stateStartMs = millis();
    Serial.printf("[%7lu мс] %s\n", static_cast<unsigned long>(stateStartMs),
                  STATE_NAMES[state]);
}

// Скільки триває стан і який наступний. Для жовтого миготливого 0 = безкінечно.
uint32_t stateDuration(State state) {
    switch (state) {
        case STATE_GREEN:       return GREEN_MS;
        case STATE_GREEN_BLINK: return GREEN_BLINK_MS;
        case STATE_YELLOW:      return YELLOW_MS;
        case STATE_RED:         return RED_MS;
        case STATE_RED_YELLOW:  return RED_YELLOW_MS;
        default:                return 0;
    }
}

State nextState(State state) {
    switch (state) {
        case STATE_GREEN:       return STATE_GREEN_BLINK;
        case STATE_GREEN_BLINK: return STATE_YELLOW;
        case STATE_YELLOW:      return STATE_RED;
        case STATE_RED:         return STATE_RED_YELLOW;
        case STATE_RED_YELLOW:  return STATE_GREEN;
        default:                return state;
    }
}

void updateTrafficLight() {
    uint32_t elapsedMs = millis() - stateStartMs;
    bool blinkOn = (elapsedMs / BLINK_HALF_PERIOD_MS) % 2 == 0;

    switch (currentState) {
        case STATE_GREEN:        setLights(false, false, true);    break;
        case STATE_GREEN_BLINK:  setLights(false, false, blinkOn); break;
        case STATE_YELLOW:       setLights(false, true, false);    break;
        case STATE_RED:          setLights(true, false, false);    break;
        case STATE_RED_YELLOW:   setLights(true, true, false);     break;
        case STATE_YELLOW_BLINK: setLights(false, blinkOn, false); break;
        default:                 setLights(false, false, false);   break;
    }

    uint32_t durationMs = stateDuration(currentState);
    if (durationMs > 0 && elapsedMs >= durationMs) {
        enterState(nextState(currentState));
    }
}

void toggleMode() {
    // З миготливого жовтого повертаємось через червоний: це безпечніше,
    // ніж одразу дати зелений.
    enterState(currentState == STATE_YELLOW_BLINK ? STATE_RED : STATE_YELLOW_BLINK);
}

void updateButton() {
    static bool stableIsPressed = false;
    static bool lastReading = false;
    static uint32_t lastChangeMs = 0;

    uint32_t now = millis();
    bool reading = digitalRead(BUTTON_IN) == LOW;  // натиснута = GND

    if (reading != lastReading) {
        lastReading = reading;
        lastChangeMs = now;
    }

    if (now - lastChangeMs >= DEBOUNCE_MS && reading != stableIsPressed) {
        stableIsPressed = reading;
        if (stableIsPressed) {
            toggleMode();
        }
    }
}

void printHelp() {
    Serial.println("Команди: n - звичайний цикл, y - жовтий миготливий, h - довідка");
    Serial.println("Кнопка BOOT: перемкнути режим");
}

void updateSerial() {
    while (Serial.available() > 0) {
        char command = Serial.read();
        if (command == 'n' && currentState == STATE_YELLOW_BLINK) {
            enterState(STATE_RED);
        } else if (command == 'y' && currentState != STATE_YELLOW_BLINK) {
            enterState(STATE_YELLOW_BLINK);
        } else if (command == 'h') {
            printHelp();
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);  // час на відкриття Serial

    pinMode(RED_OUT, OUTPUT);
    pinMode(YELLOW_OUT, OUTPUT);
    pinMode(GREEN_OUT, OUTPUT);
    pinMode(BUTTON_IN, INPUT_PULLUP);

    Serial.println();
    Serial.println("=== Світлофор за ПДР України ===");
    printHelp();
    enterState(STATE_GREEN);
}

void loop() {
    updateButton();
    updateSerial();
    updateTrafficLight();
}
