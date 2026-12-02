#include "Web.h"
#include "PowerControl.h"

WebServer server(80);

int webNixieNumber = 1234; 
int webLedEffect = 1;      
bool isNewDataAvailable = false; 
int displayMode = 0; // Domyślnie startujemy jako zegar
String currentTZ = "CET-1CEST,M3.5.0,M10.5.0/3"; // Domyślnie czas Polski (z auto-zmianą lato/zima)

// Bufor na logi (przechowuje ostatnie wiadomości)
String webLogBuffer = "--- Start Systemu ---\n";
void handleApiSysInfo() {
  bool isUsbConnected = Serial; 
  
  uint32_t heapFree = ESP.getFreeHeap();
  uint32_t heapMin = ESP.getMinFreeHeap(); // Najniższy stan RAM w historii
  uint32_t heapMax = ESP.getMaxAllocHeap(); // Największy blok RAM (fragmentacja)
  
  uint64_t uptimeSeconds = esp_timer_get_time() / 1000000ULL; 
  int32_t rssi = WiFi.RSSI(); 
  float cpuTemp = temperatureRead(); 

  // Tworzymy sztywny bufor o wielkości 256 bajtów (nie powoduje fragmentacji RAM!)
  char jsonBuffer[256];
  
  // Wrzucamy dane do JSON-a w sposób zgodny ze sztuką embedded C
  snprintf(jsonBuffer, sizeof(jsonBuffer), 
    "{\"usb\":%s,\"ram_free\":%u,\"ram_min\":%u,\"ram_max\":%u,\"uptime\":%llu,\"rssi\":%d,\"temp\":%.1f,\"light\":%d}",
    isUsbConnected ? "true" : "false", 
    heapFree, heapMin, heapMax, uptimeSeconds, rssi, cpuTemp, currentLightPercent
  );

  server.send(200, "application/json", jsonBuffer);
}
// Funkcja logująca do Seriala i na stronę WWW jednocześnie
void sysLog(String message) {
  Serial.println(message); // Wysyła na port szeregowy
  
  webLogBuffer += message + "\n";
  // Zabezpieczenie przed brakiem RAMu - trzymamy tylko ostatnie 1000 znaków
  if (webLogBuffer.length() > 1000) {
    webLogBuffer = webLogBuffer.substring(webLogBuffer.length() - 1000);
  }
}

// Nowy, zaawansowany kod HTML z dynamicznym odświeżaniem (AJAX)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Zegar Nixie ESP-S3</title>
  <style>
    body { font-family: Arial, sans-serif; text-align: center; margin-top: 20px; background-color: #121212; color: white;}
    input[type=number], select { padding: 10px; font-size: 18px; width: 200px; border-radius: 5px; }
    button { padding: 10px 20px; font-size: 18px; cursor: pointer; background-color: #ff9800; border: none; border-radius: 5px; font-weight: bold;}
    .card { background-color: #1e1e1e; padding: 20px; border-radius: 10px; display: inline-block; margin: 10px; vertical-align: top;}
    
    /* Style dla kontrolki PGOOD */
    .status-box { background-color: #2a2a2a; padding: 15px; border-radius: 10px; margin-bottom: 20px; display: inline-block;}
    .dot { height: 20px; width: 20px; background-color: #bbb; border-radius: 50%; display: inline-block; vertical-align: middle; margin-right: 10px;}
    .power-panel { max-width: 520px; }
    .power-detail { margin: 12px 0; color: #bdbdbd; font-size: 14px; }
    .power-toggle:disabled { opacity: 0.55; cursor: not-allowed; }
    .power-note { margin: 12px auto 0; max-width: 440px; font-size: 13px; line-height: 1.4; color: #bdbdbd; }
    .power-message { margin-top: 10px; font-size: 14px; color: #ffb74d; }
    
    /* Okno diagnostyczne */
    textarea { width: 90%; max-width: 600px; height: 200px; background-color: #000; color: #0f0; font-family: monospace; padding: 10px; border: 1px solid #333; border-radius: 5px; resize: none;}

    .diag-box { background-color: #112233; padding: 15px; border-radius: 10px; margin-top: 10px; text-align: left; display: inline-block; width: 90%; max-width: 600px; font-family: monospace; font-size: 16px;}
    .diag-val { color: #00bcd4; font-weight: bold; }
  </style>
</head>
<body>
  <h1>Panel Sterowania Nixie</h1>
  
  <div class="status-box power-panel">
    <span class="dot" id="pgood-dot"></span>
    <span id="pgood-text" style="font-size: 20px; font-weight: bold;">Czekam na dane...</span>
    <div id="hv-detail" class="power-detail">170V_EN: oczekiwanie na odczyt</div>
    <button id="hv-toggle" class="power-toggle" type="button" onclick="toggleHv()" disabled>Odczyt stanu...</button>
    <div id="hv-message" class="power-message" role="status" aria-live="polite"></div>
    <p class="power-note">Sterowanie 170V_EN nie jest pomiarem napięcia. Po wyłączeniu wyjście może nadal być naładowane.</p>
  </div>
  <br>

  <div class="card">
    <h3>Wyświetl na lampach (0-9999)</h3>
    <input type="number" id="numInput" min="0" max="9999" placeholder="np. 2137">
    <br><br>
    <button onclick="sendNixie()">Ustaw Cyfry</button>
  </div>

  <div class="card" style="background-color: #0d47a1;">
    <h3>Tryb Zegara (NTP)</h3>
    <select id="modeSelect" onchange="sendMode()">
      <option value="0">Tryb Zegara (Czas z sieci)</option>
      <option value="1">Tryb Ręczny (Liczba z WWW)</option>
    </select>
    <br><br>
    <select id="tzSelect" onchange="sendTZ()">
      <option value="CET-1CEST,M3.5.0,M10.5.0/3">Polska (Warszawa)</option>
      <option value="GMT0BST,M3.5.0/1,M10.5.0">Wielka Brytania (Londyn)</option>
      <option value="EST5EDT,M3.2.0,M11.1.0">USA (Nowy Jork)</option>
      <option value="JST-9">Japonia (Tokio)</option>
    </select>
  </div>

  <div class="card">
    <h3>Sterowanie LED (Wurth)</h3>
    <select id="effSelect">
      <option value="1">Efekt 1 (Tęcza)</option>
      <option value="2">Efekt 2 (Oddychanie)</option>
      <option value="3">Efekt 3 (Stroboskop)</option>
      <option value="4">Wyłącz</option>
    </select>
    <br><br>
    <button onclick="sendEffect()">Zmień Efekt</button>
  </div>

<div class="diag-box">
    <b>Diagnostyka Telemetryczna (PRO):</b><br>
    Stan portu USB: <span id="diag-usb" class="diag-val">Ładowanie...</span><br>
    Uptime (Czas pracy): <span id="diag-uptime" class="diag-val">--</span><br>
    Sygnał WiFi (RSSI): <span id="diag-rssi" class="diag-val">-- dBm</span><br>
    Temperatura CPU: <span id="diag-temp" class="diag-val">-- °C</span><br>
    Jasność otoczenia: <span id="diag-light" class="diag-val" style="color: #ffeb3b;">-- %</span><br>
    <br>
    <b>Zarządzanie Pamięcią (RAM):</b><br>
    Wolny RAM: <span id="diag-ram" class="diag-val">-- KB</span><br>
    RAM (Historyczne minimum): <span id="diag-ram-min" class="diag-val">-- KB</span><br>
    Max spójny blok: <span id="diag-ram-max" class="diag-val">-- KB</span>
    
  </div>

  <br>
  <h3>Terminal Diagnostyczny</h3>
  <textarea id="logWindow" readonly></textarea>

  <script>
    let hvEnabled = null;
    let hvRequestInFlight = false;
    let hvStatusInFlight = false;
    let powerStatusRevision = 0;

    function renderPowerStatus(data) {
      if (typeof data.hv_enabled !== 'boolean' || typeof data.pgood !== 'boolean' || typeof data.hv_starting !== 'boolean') {
        throw new Error('Nieprawidłowy status zasilania');
      }

      hvEnabled = data.hv_enabled;
      const button = document.getElementById('hv-toggle');
      button.textContent = hvEnabled ? 'Wyłącz 170 V' : 'Włącz 170 V';
      button.style.backgroundColor = hvEnabled ? '#e53935' : '#4caf50';
      button.disabled = hvRequestInFlight;
      document.getElementById('hv-detail').textContent =
        `GPIO35 / 170V_EN: ${hvEnabled ? 'HIGH' : 'LOW'} | PGOOD: ${data.pgood ? 'HIGH' : 'LOW'}`;

      let text;
      let color;
      if (!hvEnabled) {
        text = '170V_EN: WYŁĄCZONE';
        color = '#bdbdbd';
      } else if (data.hv_starting) {
        text = '170V_EN: URUCHAMIANIE';
        color = '#ffb74d';
      } else if (data.pgood) {
        text = '170V_EN: WŁĄCZONE · PGOOD OK';
        color = '#4caf50';
      } else {
        text = '170V_EN: WŁĄCZONE · BRAK PGOOD';
        color = '#f44336';
      }
      document.getElementById('pgood-dot').style.backgroundColor = color;
      document.getElementById('pgood-text').textContent = text;
      document.getElementById('pgood-text').style.color = color;
    }

    function showPowerConnectionError(message) {
      hvEnabled = null;
      const button = document.getElementById('hv-toggle');
      button.disabled = true;
      button.textContent = 'Brak połączenia';
      document.getElementById('pgood-dot').style.backgroundColor = '#bdbdbd';
      document.getElementById('pgood-text').textContent = 'Stan 170V_EN niepotwierdzony';
      document.getElementById('pgood-text').style.color = '#bdbdbd';
      document.getElementById('hv-detail').textContent = 'Oczekiwanie na odpowiedź zegara';
      document.getElementById('hv-message').textContent = message;
    }

    async function requestPowerStatus(url, options = {}) {
      const controller = new AbortController();
      const timeout = setTimeout(() => controller.abort(), 5000);
      try {
        const response = await fetch(url, { ...options, cache: 'no-store', signal: controller.signal });
        if (!response.ok) throw new Error('HTTP ' + response.status);
        return await response.json();
      } finally {
        clearTimeout(timeout);
      }
    }

    async function refreshPowerStatus() {
      if (hvRequestInFlight || hvStatusInFlight) return;
      hvStatusInFlight = true;
      const revision = ++powerStatusRevision;
      try {
        const data = await requestPowerStatus('/api/status');
        if (revision !== powerStatusRevision || hvRequestInFlight) return;
        renderPowerStatus(data);
        document.getElementById('hv-message').textContent = '';
      } catch (error) {
        if (revision !== powerStatusRevision || hvRequestInFlight) return;
        showPowerConnectionError('Nie można odczytać stanu. Sprawdź połączenie z zegarem.');
      } finally {
        hvStatusInFlight = false;
      }
    }

    async function toggleHv() {
      if (hvEnabled === null || hvRequestInFlight) return;
      const requestedEnabled = !hvEnabled;
      hvRequestInFlight = true;
      ++powerStatusRevision; // Pomijamy starsze odczyty, ktore moglyby nadpisac odpowiedz POST.
      const button = document.getElementById('hv-toggle');
      button.disabled = true;
      button.textContent = 'Wysyłanie...';
      document.getElementById('hv-message').textContent = '';
      try {
        const data = await requestPowerStatus('/api/power', {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: 'enabled=' + (requestedEnabled ? '1' : '0')
        });
        renderPowerStatus(data);
      } catch (error) {
        showPowerConnectionError('Nie potwierdzono zmiany. Sprawdzam stan ponownie — nie ponawiam polecenia.');
      } finally {
        hvRequestInFlight = false;
        button.disabled = hvEnabled === null;
      }
    }

    refreshPowerStatus();

    // Funkcje wysyłające dane w tle (bez przeładowania strony)
    function sendNixie() {
      let num = document.getElementById('numInput').value;
      fetch('/setNixie?num=' + num);
    }
    
    function sendEffect() {
      let eff = document.getElementById('effSelect').value;
      fetch('/setEffect?eff=' + eff);
    }

    // Odświeżanie danych co 1 sekundę
    setInterval(() => {
      // 1. Pobieranie statusu (PGOOD)
      refreshPowerStatus();

      // 2. Pobieranie logów (TO WYPAROWAŁO W TRAKCIE KOPIOWANIA!)
      fetch('/api/logs').then(r => r.text()).then(text => {
        let ta = document.getElementById('logWindow');
        if(ta.value !== text) {
          ta.value = text;
          ta.scrollTop = ta.scrollHeight; // Automatyczne przewijanie w dół
        }
      }).catch(e => console.log("Błąd logów"));

      // 3. Pobieranie diagnostyki sprzętowej
      fetch('/api/sysinfo').then(r => r.json()).then(data => {
        let usbSpan = document.getElementById('diag-usb');
        if (data.usb) {
          usbSpan.innerText = "Aktywny (OK)";
          usbSpan.style.color = "#4caf50";
        } else {
          usbSpan.innerText = "BŁĄD PHY / ODŁĄCZONY";
          usbSpan.style.color = "#f44336";
        }
        
        // Formatowanie czasu (z sekund na np. 2h 15m 10s)
        let hours = Math.floor(data.uptime / 3600);
        let minutes = Math.floor((data.uptime % 3600) / 60);
        let seconds = data.uptime % 60;
        document.getElementById('diag-uptime').innerText = `${hours}h ${minutes}m ${seconds}s`;
        
        document.getElementById('diag-rssi').innerText = data.rssi + " dBm";
        document.getElementById('diag-temp').innerText = data.temp + " °C";
        document.getElementById('diag-light').innerText = data.light + " %";
        
        document.getElementById('diag-ram').innerText = (data.ram_free / 1024).toFixed(1) + " KB";
        document.getElementById('diag-ram-min').innerText = (data.ram_min / 1024).toFixed(1) + " KB";
        document.getElementById('diag-ram-max').innerText = (data.ram_max / 1024).toFixed(1) + " KB";
      }).catch(e => console.log("Błąd odczytu telemetrii"));
      
    }, 1000);
    function sendMode() {
      let mode = document.getElementById('modeSelect').value;
      fetch('/setMode?mode=' + mode);
    }

    function sendTZ() {
      let tz = document.getElementById('tzSelect').value;
      fetch('/setTZ?tz=' + tz);
    }
  </script>
</body>
</html>
)rawliteral";

// --- Endpointy serwera ---

void handleRoot() {
  server.send(200, "text/html", index_html);
}

// Wysyła status w formacie JSON
void handleApiStatus() {
  char json[96];
  snprintf(json, sizeof(json), "{\"pgood\":%s,\"hv_enabled\":%s,\"hv_starting\":%s}",
    isPowerGood() ? "true" : "false",
    isNixiePowerEnabled() ? "true" : "false",
    isNixiePowerStarting() ? "true" : "false");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleSetPower() {
  if (!server.hasArg("enabled") || (server.arg("enabled") != "0" && server.arg("enabled") != "1")) {
    server.send(400, "application/json", "{\"error\":\"Parametr enabled musi miec wartosc 0 albo 1\"}");
    return;
  }

  const bool active = server.arg("enabled") == "1";
  const bool changed = active != isNixiePowerEnabled();
  setNixiePower(active);
  if (changed) {
    sysLog(active ? "WWW: 170V_EN WLACZONE (GPIO35=HIGH)" : "WWW: 170V_EN WYLACZONE (GPIO35=LOW)");
  }
  handleApiStatus();
}

// Wysyła czysty tekst z logami
void handleApiLogs() {
  server.send(200, "text/plain", webLogBuffer);
}

void handleSetNixie() {
  if (server.hasArg("num")) {
    webNixieNumber = server.arg("num").toInt();
    isNewDataAvailable = true;
    sysLog("WWW: Ustawiono liczbe -> " + String(webNixieNumber));
  }
  server.send(200, "text/plain", "OK"); // Zwraca tylko "OK" bez przeładowania
}

void handleSetEffect() {
  if (server.hasArg("eff")) {
    webLedEffect = server.arg("eff").toInt();
    sysLog("WWW: Zmieniono efekt LED na -> " + String(webLedEffect));
  }
  server.send(200, "text/plain", "OK");
}
void handleSetMode() {
  if (server.hasArg("mode")) {
    displayMode = server.arg("mode").toInt();
    sysLog(displayMode == 0 ? "WWW: Przelaczono na Tryb Zegara (NTP)" : "WWW: Przelaczono na Tryb Reczny");
  }
  server.send(200, "text/plain", "OK");
}

void handleSetTZ() {
  if (server.hasArg("tz")) {
    currentTZ = server.arg("tz");
    // Natychmiastowa aktualizacja strefy czasowej w rdzeniu ESP32!
    setenv("TZ", currentTZ.c_str(), 1);
    tzset();
    sysLog("WWW: Zmieniono strefe czasowa!");
  }
  server.send(200, "text/plain", "OK");
}

void setupWebServer(const char* ssid, const char* password) {
  sysLog("Laczenie z siecia WiFi: " + String(ssid));
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  sysLog("Polaczono z WiFi!");
  sysLog("IP: " + WiFi.localIP().toString());

  server.on("/", handleRoot);
  server.on("/setNixie", handleSetNixie);
  server.on("/setEffect", handleSetEffect);
  
  // Nowe ścieżki dla JavaScriptu
  server.on("/api/status", handleApiStatus);
  server.on("/api/power", HTTP_POST, handleSetPower);
  server.on("/api/logs", handleApiLogs);
  server.on("/api/sysinfo", handleApiSysInfo); 

  server.on("/setMode", handleSetMode);
  server.on("/setTZ", handleSetTZ);

  server.begin();
  sysLog("Serwer WWW uruchomiony.");
}

void handleWebServer() {
  server.handleClient();
}
