#include <Arduino.h>
#include "WurthLED.h" 
#include "Nixie.h"
#include "PowerControl.h"
#include "Private.h"
#include "Web.h"
#include <ArduinoOTA.h>
#include <time.h>

#define LDR_PIN 1

#define T1_A 4
#define T1_B 5
#define T1_C 6
#define T1_D 7

// Lampa 2 (U2)
#define T2_A 8
#define T2_B 9
#define T2_C 10
#define T2_D 11

// Lampa 3 (U3)
#define T3_A 12
#define T3_B 13
#define T3_C 14
#define T3_D 15

// Lampa 4 (U4)
#define T4_A 21
#define T4_B 18
#define T4_C 17
#define T4_D 16


// Inicjalizacja pojedynczych lamp
NixieTube tube1(T1_A, T1_B, T1_C, T1_D);
NixieTube tube2(T2_A, T2_B, T2_C, T2_D);
NixieTube tube3(T3_A, T3_B, T3_C, T3_D);
NixieTube tube4(T4_A, T4_B, T4_C, T4_D);

// Inicjalizacja kontrolera wyświetlacza
// --- USTAWIENIE KOLEJNOŚCI LAMP ---
// Zmień na 'false', jeśli kiedyś zrobisz nową płytkę z normalną kolejnością
#define REVERSE_TUBES true 

#if REVERSE_TUBES
  // Odwrócona kolejność (lampa 4 jako pierwsza od lewej)
  NixieDisplay display(tube4, tube3, tube2, tube1);
#else
  // Normalna kolejność
  NixieDisplay display(tube1, tube2, tube3, tube4);
#endif


const int ONLINE_PIN = 36;
const int ERROR_PIN = 37;

const char* ssid = SECRET_WIFI_SSID;
const char* password = SECRET_WIFI_PASS;

uint32_t lastStatusPrint = 0;
uint32_t lastBlinkUpdate = 0; 
bool onlineLedState = false;  
int currentLightPercent = 0;
uint32_t lastLdrRead = 0; 
uint32_t lastNixieUpdate = 0;
bool pgoodFaultActive = false;

void setup() {
    // EN pozostaje LOW od poczatku startu, takze podczas laczenia z Wi-Fi.
    setupNixiePower();
    Serial.begin(9600);
    delay(2000); 
    sysLog("\n--- BOOT: ESP32-S3 Start ---");
    analogReadResolution(12);

    pinMode(LED_PIN, OUTPUT); 
    digitalWrite(LED_PIN, LOW);
    pinMode(LDR_PIN, INPUT);
    pinMode(ONLINE_PIN, OUTPUT);
    pinMode(ERROR_PIN, OUTPUT);

    display.begin();
    
    // DODANE: Uruchomienie połączenia Wi-Fi i serwera WWW
    setupWebServer(ssid, password);

    // Konfiguracja OTA
    ArduinoOTA.setHostname("Zegar-Nixie-S3"); // Nazwa widoczna w sieci
    
    // Opcjonalnie hasło do wgrywania kodu:
    // ArduinoOTA.setPassword("admin123");

    ArduinoOTA.onStart([]() {
        sysLog("OTA: Start aktualizacji...");
        // Tutaj możesz np. wyłączyć lampy Nixie na czas wgrywania
    });
    
    ArduinoOTA.onEnd([]() {
        sysLog("\nOTA: Zakończono sukcesem!");
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        // Możesz wysyłać postęp na Serial (jeśli akurat działa)
        Serial.printf("Postep: %u%%\r", (progress / (total / 100)));
    });

    ArduinoOTA.onError([](ota_error_t error) {
        sysLog("OTA: Błąd!");
    });

    ArduinoOTA.begin();
    
    sysLog("System: Setup zakonczony. Wchodze w loop().");

    // --- KONFIGURACJA ZEGARA NTP ---
    Serial.println("System: Laczenie z serwerami czasu NTP...");
    // Ustawiamy serwery (główny i zapasowe)
    configTime(0, 0, "pool.ntp.org", "time.nist.gov", "time.windows.com");
    // Wgrywamy naszą domyślną strefę (Polska)
    setenv("TZ", currentTZ.c_str(), 1);
    tzset();
    Serial.println("System: Czas NTP skonfigurowany!");
}

void loop() {
    uint32_t currentMillis = millis();

    // DODANE: Musimy pozwolić serwerowi WWW obsłużyć użytkowników przeglądarki
    handleWebServer();
    ArduinoOTA.handle(); // Sprawdza, czy ktoś nie chce wgrać nowego kodu

    // 1. EFEKT LED - teraz sterowany ze strony internetowej
    // Funkcja pobiera efekt ze zmiennej webLedEffect (którą zmienia nasz plik WebController.cpp)
    runEffect(webLedEffect); 

 // 2. OBSŁUGA LAMP NIXIE (Tryb Zegara vs Tryb Ręczny)
    if (displayMode == 0) {
        // --- TRYB ZEGARA (NTP) ---
        // Aktualizujemy czas np. co 1 sekundę
        if (currentMillis - lastNixieUpdate >= 1000) {
            lastNixieUpdate = currentMillis;
            
            struct tm timeinfo;
            if (getLocalTime(&timeinfo, 0)) {
                // Mamy poprawny czas! Sklejamy godziny i minuty w jedną liczbę
                // Np. 14:05 -> 14 * 100 + 5 = 1405
                uint16_t timeNumber = (timeinfo.tm_hour * 100) + timeinfo.tm_min;
                display.setNumber(timeNumber);
            } else {
                // Jeśli jeszcze nie zsynchronizował się po włączeniu prądu
                // sysLog("Czekam na synchronizacje NTP..."); // Możesz to odkomentować do testów
            }
        }
    } else {
        // --- TRYB RĘCZNY (WWW) ---
        if (isNewDataAvailable) {
            display.setNumber(webNixieNumber);
            isNewDataAvailable = false;
        }
    }
    // 3. MIGANIE DIODY ONLINE CO 2 SEKUNDY
    if (currentMillis - lastBlinkUpdate >= 2000) {
        lastBlinkUpdate = currentMillis;
        onlineLedState = !onlineLedState; 
        digitalWrite(ONLINE_PIN, onlineLedState ? HIGH : LOW); 
        sysLog("Online led blink");
    }

    // 4. MONITOROWANIE PGOOD I PRINTOWANIE (Co 1 sekundę)

    if (currentMillis - lastStatusPrint >= 1000) {
        lastStatusPrint = currentMillis;
        
        // Brak PGOOD jest awaria tylko przy wlaczonym EN, po czasie rozruchu.
        bool pgoodFault = isNixiePowerEnabled() && !isNixiePowerStarting() && !isPowerGood();
        digitalWrite(ERROR_PIN, pgoodFault ? HIGH : LOW);
        if (pgoodFault && !pgoodFaultActive) {
            sysLog("ALARM: BRAK SYGNALU PGOOD - SPRAWDZ ZASILANIE 170V!");
        }
        pgoodFaultActive = pgoodFault;
    }
    if (currentMillis - lastLdrRead >= 500) {
        lastLdrRead = currentMillis;

        int rawAdc = analogRead(LDR_PIN);

        // Przeliczenie surowej wartości ADC (0-4095) na ludzkie procenty (0-100%)
        currentLightPercent = map(rawAdc, 0, 4095, 0, 100);
        
        // Zabezpieczenie przed błędem ujemnym lub przekroczeniem 100%
        currentLightPercent = constrain(currentLightPercent, 0, 100);
    }
}
