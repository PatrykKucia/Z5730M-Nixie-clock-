#include <Arduino.h>
#include "PowerControl.h"

namespace {
constexpr uint8_t NIXIE_HV_EN_PIN = 35;
constexpr uint8_t PGOOD_PIN = 2;
constexpr uint32_t POWER_STARTUP_MS = 250;

bool powerEnabled = false;
uint32_t powerEnabledAt = 0;
}

void setupNixiePower() {
    pinMode(NIXIE_HV_EN_PIN, OUTPUT);
    digitalWrite(NIXIE_HV_EN_PIN, LOW);
    pinMode(PGOOD_PIN, INPUT);
    powerEnabled = false;
    powerEnabledAt = 0;
}

void setNixiePower(bool active) {
    if (active == powerEnabled) {
        return;
    }

    digitalWrite(NIXIE_HV_EN_PIN, active ? HIGH : LOW);
    powerEnabled = active;
    powerEnabledAt = active ? millis() : 0;
}

bool isNixiePowerEnabled() {
    return powerEnabled;
}

bool isNixiePowerStarting() {
    return powerEnabled && uint32_t(millis() - powerEnabledAt) < POWER_STARTUP_MS;
}

bool isPowerGood() {
    return digitalRead(PGOOD_PIN) == HIGH;
}
