/*
 * ============================================================
 *  Smart Fire & Smoke Detection System — Configuration
 * ============================================================
 *  All tuneable parameters in one place.
 *  Update WiFi credentials and Telegram tokens before flashing.
 * ============================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

// ─── WiFi Credentials ───────────────────────────────────────
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// ─── Telegram Bot ────────────────────────────────────────────
// 1. Open Telegram → search @BotFather → /newbot → copy token
// 2. Search @myidbot → /getid → copy your chat ID
#define TELEGRAM_BOT_TOKEN  "YOUR_BOT_TOKEN"
#define TELEGRAM_CHAT_ID    "YOUR_CHAT_ID"

// ─── Pin Definitions ─────────────────────────────────────────
#define PIN_MQ2         A0      // Analog — smoke sensor (USE VOLTAGE DIVIDER!)
#define PIN_DHT         D4      // Digital — DHT11 data pin
#define PIN_BUZZER      D5      // Digital — piezo buzzer
#define PIN_LED_RED     D6      // Digital — red alert LED
#define PIN_LED_GREEN   D7      // Digital — green status LED

// ─── DHT Sensor Type ─────────────────────────────────────────
#define DHT_TYPE        DHT11   // Change to DHT22 if using that sensor

// ─── Smoke Thresholds (0–1024 ADC range) ─────────────────────
#define SMOKE_NORMAL         200    // Below this = clean air
#define SMOKE_WARNING        350    // Elevated smoke
#define SMOKE_DANGER         500    // High smoke — likely fire
#define SMOKE_CRITICAL       700    // Extreme smoke

// ─── Temperature Thresholds (°C) ─────────────────────────────
#define TEMP_NORMAL          35.0f  // Below this = normal
#define TEMP_WARNING         45.0f  // Elevated temperature
#define TEMP_DANGER          60.0f  // High temperature
#define TEMP_CRITICAL        80.0f  // Extreme temperature

// ─── Rate of Change Thresholds ───────────────────────────────
// How fast values are rising per second
#define SMOKE_ROC_WARNING    5.0f   // Smoke rising moderately
#define SMOKE_ROC_DANGER     15.0f  // Smoke rising rapidly
#define TEMP_ROC_WARNING     0.5f   // Temp rising moderately (°C/s)
#define TEMP_ROC_DANGER      1.5f   // Temp rising rapidly (°C/s)

// ─── Risk Score Thresholds ───────────────────────────────────
#define RISK_SCORE_WARNING   3
#define RISK_SCORE_DANGER    6
#define RISK_SCORE_CRITICAL  9

// ─── Timing (milliseconds) ──────────────────────────────────
#define SENSOR_READ_INTERVAL     2000    // Read sensors every 2s
#define WEBSOCKET_PUSH_INTERVAL  2000    // Push data to dashboard every 2s
#define TELEGRAM_COOLDOWN        30000   // Min 30s between Telegram alerts
#define TELEGRAM_CHECK_INTERVAL  5000    // Check for Telegram commands every 5s
#define WIFI_RECONNECT_INTERVAL  10000   // Retry WiFi every 10s if disconnected

// ─── Moving Average ──────────────────────────────────────────
#define SMOOTHING_WINDOW     10     // Number of samples for moving average
#define ROC_WINDOW_MS        5000   // Rate of change calculated over 5s

// ─── Web Server ──────────────────────────────────────────────
#define WEB_SERVER_PORT      80
#define WEBSOCKET_PATH       "/ws"

// ─── mDNS Hostname ──────────────────────────────────────────
#define MDNS_HOSTNAME        "firedetector"   // Access via http://firedetector.local

// ─── System ──────────────────────────────────────────────────
#define FIRMWARE_VERSION     "1.0.0"
#define MQ2_WARMUP_MS        20000   // 20s warm-up for MQ-2 sensor
#define MAX_ALERT_LOG        50      // Max alert entries kept in memory
#define BUZZER_FREQ_WARNING  1000    // Hz
#define BUZZER_FREQ_DANGER   2000    // Hz
#define BUZZER_FREQ_CRITICAL 3000    // Hz

#endif // CONFIG_H
