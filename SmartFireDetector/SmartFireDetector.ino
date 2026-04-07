/*
 * ============================================================
 *  Smart Fire & Smoke Detection System
 * ============================================================
 *  Main Arduino sketch — entry point.
 *
 *  Hardware:
 *    - ESP8266 (NodeMCU)
 *    - MQ-2 Smoke Sensor  → A0 (with voltage divider!)
 *    - DHT11 Temp/Humidity → D4
 *    - Buzzer              → D5
 *    - Red LED             → D6
 *    - Green LED           → D7
 *
 *  Features:
 *    1. Real-time smoke and temperature monitoring
 *    2. Predictive fire risk scoring (multi-factor)
 *    3. Web dashboard via WebSocket (http://<device-ip>)
 *    4. Telegram bot alerts with commands
 *    5. mDNS support (http://firedetector.local)
 *
 *  Libraries required:
 *    - DHT sensor library (Adafruit)
 *    - ESPAsyncWebServer (me-no-dev)
 *    - ESPAsyncTCP (me-no-dev)
 *    - ArduinoJson (Benoît Blanchon)
 *    - UniversalTelegramBot (Brian Lough)
 *    - LittleFS (built-in with ESP8266 core)
 *
 *  Setup:
 *    1. Update WiFi credentials in config.h
 *    2. Create Telegram bot via @BotFather, update token in config.h
 *    3. Get chat ID via @myidbot, update in config.h
 *    4. Upload sketch to ESP8266
 *    5. Upload data/ folder via "ESP8266 LittleFS Data Upload"
 *    6. Open Serial Monitor at 115200 baud
 *    7. Access dashboard at the IP shown in Serial Monitor
 *
 * ============================================================
 */

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

#include "config.h"
#include "sensor_manager.h"
#include "prediction_engine.h"
#include "alert_manager.h"
#include "web_dashboard.h"

// ─── Module instances ────────────────────────────────────────
SensorManager    sensorMgr;
PredictionEngine predEngine;
AlertManager     alertMgr;
WebDashboard     dashboard;

// ─── Timing ──────────────────────────────────────────────────
unsigned long lastSensorRead  = 0;
unsigned long lastWsPush      = 0;
unsigned long lastWifiCheck   = 0;

// ─── WiFi connection ─────────────────────────────────────────
void connectWiFi() {
    Serial.println();
    Serial.print(F("[WIFI] Connecting to "));
    Serial.println(WIFI_SSID);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print(F("."));
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.println(F("[WIFI] ✓ Connected!"));
        Serial.print(F("[WIFI] IP Address: "));
        Serial.println(WiFi.localIP());
        Serial.print(F("[WIFI] Signal: "));
        Serial.print(WiFi.RSSI());
        Serial.println(F(" dBm"));
    } else {
        Serial.println();
        Serial.println(F("[WIFI] ✗ Connection failed. Will retry..."));
    }
}

// ─── mDNS setup ─────────────────────────────────────────────
void setupMDNS() {
    if (MDNS.begin(MDNS_HOSTNAME)) {
        Serial.print(F("[mDNS] ✓ Hostname: http://"));
        Serial.print(MDNS_HOSTNAME);
        Serial.println(F(".local"));
        MDNS.addService("http", "tcp", WEB_SERVER_PORT);
    } else {
        Serial.println(F("[mDNS] ✗ Failed to start mDNS"));
    }
}

// ─── Print startup banner ────────────────────────────────────
void printBanner() {
    Serial.println(F("\n"
        "╔══════════════════════════════════════════╗\n"
        "║   🔥 Smart Fire & Smoke Detector v" FIRMWARE_VERSION "  ║\n"
        "║          ESP8266 IoT System              ║\n"
        "╚══════════════════════════════════════════╝\n"
    ));
}

// ═════════════════════════════════════════════════════════════
//  SETUP
// ═════════════════════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    delay(100);
    
    printBanner();
    
    // 1. Connect to WiFi
    connectWiFi();
    
    // 2. Setup mDNS
    setupMDNS();
    
    // 3. Initialize sensor manager
    Serial.println(F("\n─── Initializing Modules ───"));
    sensorMgr.begin();
    
    // 4. Initialize alert manager (Telegram bot)
    alertMgr.begin();
    
    // 5. Initialize web dashboard
    dashboard.begin(&alertMgr);
    
    Serial.println(F("\n─── System Ready ───"));
    Serial.print(F("Free Heap: "));
    Serial.print(ESP.getFreeHeap());
    Serial.println(F(" bytes"));
    Serial.println(F("Waiting for MQ-2 sensor warm-up...\n"));
}

// ═════════════════════════════════════════════════════════════
//  MAIN LOOP
// ═════════════════════════════════════════════════════════════
void loop() {
    unsigned long now = millis();
    
    // ── WiFi reconnection ──
    if (WiFi.status() != WL_CONNECTED && now - lastWifiCheck >= WIFI_RECONNECT_INTERVAL) {
        Serial.println(F("[WIFI] Reconnecting..."));
        WiFi.reconnect();
        lastWifiCheck = now;
    }
    
    // ── mDNS update ──
    MDNS.update();
    
    // ── Read sensors ──
    if (sensorMgr.update()) {
        SensorData data = sensorMgr.getData();
        
        // ── Run prediction engine ──
        RiskAssessment risk = predEngine.evaluate(
            data.smokeSmoothed,
            data.temperature,
            data.smokeRateOfChange,
            data.tempRateOfChange
        );
        
        // ── Handle alerts (buzzer, LEDs, Telegram) ──
        alertMgr.handleAlert(risk.level, data, risk);
        
        // ── Push to WebSocket dashboard ──
        if (now - lastWsPush >= WEBSOCKET_PUSH_INTERVAL) {
            dashboard.pushSensorData(data, risk);
            lastWsPush = now;
        }
        
        // ── Serial output ──
        Serial.printf("[DATA] Smoke: %.0f | Temp: %.1f°C | Hum: %.0f%% | "
                      "SRoC: %.1f | TRoC: %.2f | Risk: %s (%d) | Heap: %d\n",
                      data.smokeSmoothed, data.temperature, data.humidity,
                      data.smokeRateOfChange, data.tempRateOfChange,
                      PredictionEngine::riskLevelToString(risk.level),
                      risk.totalScore, ESP.getFreeHeap());
    }
    
    // ── Update alert manager (buzzer patterns, Telegram commands) ──
    alertMgr.update();
    
    // ── Update dashboard (WebSocket cleanup) ──
    dashboard.update();
    
    // Small yield to prevent WDT reset
    yield();
}
