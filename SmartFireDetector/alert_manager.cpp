/*
 * ============================================================
 *  Alert Manager — Implementation
 * ============================================================
 */

#include "alert_manager.h"

AlertManager::AlertManager()
    : _bot(nullptr),
      _currentLevel(RISK_SAFE), _previousLevel(RISK_SAFE),
      _alarmSilenced(false),
      _lastTelegramSend(0), _lastTelegramCheck(0),
      _lastBuzzerToggle(0), _buzzerState(false),
      _alertHead(0), _alertCount(0)
{}

void AlertManager::begin() {
    // Initialize output pins
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_GREEN, HIGH); // Green ON = system ready
    
    // Initialize Telegram bot
    _wifiClient.setInsecure(); // Skip SSL cert verification (simpler for ESP8266)
    _bot = new UniversalTelegramBot(TELEGRAM_BOT_TOKEN, _wifiClient);
    
    // Send startup message
    String startMsg = String(F("🟢 Smart Fire Detector Online\n"));
    startMsg += F("Firmware: v");
    startMsg += FIRMWARE_VERSION;
    startMsg += F("\nIP: ");
    startMsg += WiFi.localIP().toString();
    startMsg += F("\nDashboard: http://");
    startMsg += WiFi.localIP().toString();
    startMsg += F("\n\nCommands:\n/status — Current readings\n/silence — Silence alarm\n/test — Test alarm");
    
    _bot->sendMessage(TELEGRAM_CHAT_ID, startMsg, "");
    
    Serial.println(F("[ALERT] Alert Manager initialized"));
    Serial.println(F("[ALERT] Telegram startup message sent"));
}

void AlertManager::handleAlert(RiskLevel newLevel, const SensorData &data, 
                                const RiskAssessment &assessment) {
    _previousLevel = _currentLevel;
    _currentLevel = newLevel;
    
    // Update physical indicators
    _updateLEDs();
    
    // If alarm was silenced and level drops to safe, un-silence
    if (_alarmSilenced && newLevel == RISK_SAFE) {
        _alarmSilenced = false;
    }
    
    // Send Telegram alert on state TRANSITIONS only (with cooldown)
    if (newLevel != _previousLevel && newLevel > RISK_SAFE) {
        unsigned long now = millis();
        if (now - _lastTelegramSend >= TELEGRAM_COOLDOWN) {
            _sendTelegramAlert(data, assessment);
            _lastTelegramSend = now;
        }
        
        // Log the alert
        _addAlertLog(newLevel, data.smokeSmoothed, data.temperature, 
                     assessment.description);
    }
    
    // Log transition to safe as well
    if (newLevel == RISK_SAFE && _previousLevel != RISK_SAFE) {
        _addAlertLog(RISK_SAFE, data.smokeSmoothed, data.temperature, 
                     "System returned to SAFE state");
        
        // Notify on Telegram
        unsigned long now = millis();
        if (now - _lastTelegramSend >= TELEGRAM_COOLDOWN) {
            String msg = String(F("✅ All Clear\n"));
            msg += F("System returned to safe levels.\n");
            msg += F("Smoke: "); msg += String(data.smokeSmoothed, 0);
            msg += F(" | Temp: "); msg += String(data.temperature, 1); msg += F("°C");
            _bot->sendMessage(TELEGRAM_CHAT_ID, msg, "");
            _lastTelegramSend = now;
        }
    }
}

void AlertManager::update() {
    // Non-blocking buzzer patterns based on current risk level
    if (!_alarmSilenced) {
        _updateBuzzer();
    } else {
        _buzzerOff();
    }
    
    // Periodically check for Telegram commands
    unsigned long now = millis();
    if (now - _lastTelegramCheck >= TELEGRAM_CHECK_INTERVAL) {
        checkTelegramCommands();
        _lastTelegramCheck = now;
    }
}

void AlertManager::_updateBuzzer() {
    unsigned long now = millis();
    unsigned long interval;
    
    switch (_currentLevel) {
        case RISK_SAFE:
            _buzzerOff();
            return;
            
        case RISK_WARNING:
            interval = 1000; // Slow beep: 1s on/off
            if (now - _lastBuzzerToggle >= interval) {
                _buzzerState = !_buzzerState;
                if (_buzzerState) {
                    tone(PIN_BUZZER, BUZZER_FREQ_WARNING);
                } else {
                    noTone(PIN_BUZZER);
                }
                _lastBuzzerToggle = now;
            }
            break;
            
        case RISK_DANGER:
            interval = 300; // Fast beep: 300ms on/off
            if (now - _lastBuzzerToggle >= interval) {
                _buzzerState = !_buzzerState;
                if (_buzzerState) {
                    tone(PIN_BUZZER, BUZZER_FREQ_DANGER);
                } else {
                    noTone(PIN_BUZZER);
                }
                _lastBuzzerToggle = now;
            }
            break;
            
        case RISK_CRITICAL:
            // Continuous high-pitched alarm
            tone(PIN_BUZZER, BUZZER_FREQ_CRITICAL);
            break;
    }
}

void AlertManager::_buzzerOff() {
    noTone(PIN_BUZZER);
    _buzzerState = false;
}

void AlertManager::_updateLEDs() {
    switch (_currentLevel) {
        case RISK_SAFE:
            digitalWrite(PIN_LED_GREEN, HIGH);
            digitalWrite(PIN_LED_RED, LOW);
            break;
        case RISK_WARNING:
            // Both LEDs = yellow-ish
            digitalWrite(PIN_LED_GREEN, HIGH);
            digitalWrite(PIN_LED_RED, HIGH);
            break;
        case RISK_DANGER:
        case RISK_CRITICAL:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            break;
    }
}

void AlertManager::_sendTelegramAlert(const SensorData &data, 
                                       const RiskAssessment &assessment) {
    String emoji = PredictionEngine::riskLevelToEmoji(assessment.level);
    String levelStr = PredictionEngine::riskLevelToString(assessment.level);
    
    String msg = emoji;
    msg += F(" FIRE ALERT: ");
    msg += levelStr;
    msg += F("\n\n");
    msg += assessment.description;
    msg += F("\n\n📊 Sensor Readings:\n");
    msg += F("💨 Smoke: "); msg += String(data.smokeSmoothed, 0);
    msg += F(" (rate: "); msg += String(data.smokeRateOfChange, 1); msg += F("/s)\n");
    msg += F("🌡️ Temp: "); msg += String(data.temperature, 1); msg += F("°C");
    msg += F(" (rate: "); msg += String(data.tempRateOfChange, 2); msg += F("°C/s)\n");
    msg += F("💧 Humidity: "); msg += String(data.humidity, 0); msg += F("%\n\n");
    msg += F("🎯 Risk Score: "); msg += String(assessment.totalScore);
    msg += F("\n\n🔗 Dashboard: http://");
    msg += WiFi.localIP().toString();

    _bot->sendMessage(TELEGRAM_CHAT_ID, msg, "");
    Serial.print(F("[ALERT] Telegram alert sent: "));
    Serial.println(levelStr);
}

void AlertManager::silenceAlarm() {
    _alarmSilenced = true;
    _buzzerOff();
    Serial.println(F("[ALERT] Alarm silenced by user"));
    
    _addAlertLog(_currentLevel, 0, 0, "Alarm silenced by user");
}

void AlertManager::triggerTestAlarm() {
    Serial.println(F("[ALERT] Test alarm triggered"));
    tone(PIN_BUZZER, BUZZER_FREQ_CRITICAL, 2000); // 2 second test
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, LOW);
    
    _addAlertLog(RISK_DANGER, 0, 0, "Test alarm triggered");
    
    // Send test message to Telegram
    String msg = F("🧪 Test Alarm Triggered\nThis is a test notification from your Smart Fire Detector.");
    _bot->sendMessage(TELEGRAM_CHAT_ID, msg, "");
}

void AlertManager::_addAlertLog(RiskLevel level, float smoke, float temp, 
                                 const char* msg) {
    _alertLog[_alertHead].timestamp   = millis();
    _alertLog[_alertHead].level       = level;
    _alertLog[_alertHead].smoke       = smoke;
    _alertLog[_alertHead].temperature = temp;
    strncpy(_alertLog[_alertHead].message, msg, 79);
    _alertLog[_alertHead].message[79] = '\0';
    
    _alertHead = (_alertHead + 1) % MAX_ALERT_LOG;
    if (_alertCount < MAX_ALERT_LOG) _alertCount++;
}

int AlertManager::getAlertCount() {
    return _alertCount;
}

AlertLogEntry AlertManager::getAlert(int index) {
    if (index < 0 || index >= _alertCount) {
        AlertLogEntry empty;
        memset(&empty, 0, sizeof(empty));
        return empty;
    }
    // Read from oldest to newest
    int actualIdx = (_alertHead - _alertCount + index + MAX_ALERT_LOG) % MAX_ALERT_LOG;
    return _alertLog[actualIdx];
}

void AlertManager::clearAlerts() {
    _alertHead = 0;
    _alertCount = 0;
    Serial.println(F("[ALERT] Alert log cleared"));
}

void AlertManager::checkTelegramCommands() {
    int numNewMessages = _bot->getUpdates(_bot->last_message_received + 1);
    
    while (numNewMessages) {
        for (int i = 0; i < numNewMessages; i++) {
            String chatId = String(_bot->messages[i].chat_id);
            String text = _bot->messages[i].text;
            
            if (text == "/status") {
                String msg = F("📊 Current Status\n");
                msg += F("Risk Level: "); 
                msg += PredictionEngine::riskLevelToString(_currentLevel);
                msg += F("\nDashboard: http://");
                msg += WiFi.localIP().toString();
                _bot->sendMessage(chatId, msg, "");
            }
            else if (text == "/silence") {
                silenceAlarm();
                _bot->sendMessage(chatId, F("🔇 Alarm silenced"), "");
            }
            else if (text == "/test") {
                triggerTestAlarm();
            }
            else if (text == "/start" || text == "/help") {
                String msg = F("🔥 Smart Fire Detector Bot\n\n");
                msg += F("/status — Current readings\n");
                msg += F("/silence — Silence alarm\n");
                msg += F("/test — Test alarm\n");
                msg += F("/help — Show commands");
                _bot->sendMessage(chatId, msg, "");
            }
        }
        numNewMessages = _bot->getUpdates(_bot->last_message_received + 1);
    }
}
