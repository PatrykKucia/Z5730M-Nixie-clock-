#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_timer.h" 

// Deklaracje funkcji
void setupWebServer(const char* ssid, const char* password);
void handleWebServer();
void handleApiSysInfo();

// Nasza nowa funkcja do logowania (zastępuje Serial.println)
void sysLog(String message);

// Zmienne globalne
extern int webNixieNumber;
extern int webLedEffect;
extern bool isNewDataAvailable;
extern int currentLightPercent;
extern int displayMode; 
extern String currentTZ;
