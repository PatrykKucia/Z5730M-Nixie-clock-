#pragma once

void setupNixiePower();
void setNixiePower(bool active);
// Stan zadany na EN, bez pomiaru napiecia wyjsciowego.
bool isNixiePowerEnabled();
bool isNixiePowerStarting();
bool isPowerGood();
