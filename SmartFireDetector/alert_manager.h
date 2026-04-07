/*
 * ============================================================
 *  Alert Manager — Header
 * ============================================================
 *  Handles Telegram notifications, buzzer patterns, and LED
 *  indicators based on risk level. Sends Telegram messages
 *  only on state transitions with cooldown to prevent spam.
 * ============================================================
 */

#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "config.h"
#include "prediction_engine.h"
#include "sensor_manager.h"

struct AlertLogEntry {
    unsigned long timestamp;
    RiskLevel     level;
    float         smoke;
    float         temperature;
    char          message[80];
};

class AlertManager {
public:
    AlertManager();
    void begin();
    void handleAlert(RiskLevel newLevel, const SensorData &data, const RiskAssessment &assessment);
    void update();  // Call in loop for non-blocking buzzer patterns
    void silenceAlarm();
    void triggerTestAlarm();
    
    // Alert log access
    int getAlertCount();
    AlertLogEntry getAlert(int index);
    void clearAlerts();
    
    // Telegram command check
    void checkTelegramCommands();

private:
    WiFiClientSecure _wifiClient;
    UniversalTelegramBot* _bot;
    
    RiskLevel _currentLevel;
    RiskLevel _previousLevel;
    bool      _alarmSilenced;
    
    // Timing
    unsigned long _lastTelegramSend;
    unsigned long _lastTelegramCheck;
    unsigned long _lastBuzzerToggle;
    bool          _buzzerState;
    
    // Alert log (circular buffer)
    AlertLogEntry _alertLog[MAX_ALERT_LOG];
    int           _alertHead;
    int           _alertCount;
    
    // Buzzer control
    void _updateBuzzer();
    void _buzzerOff();
    
    // LED control
    void _updateLEDs();
    
    // Telegram
    void _sendTelegramAlert(const SensorData &data, const RiskAssessment &assessment);
    void _addAlertLog(RiskLevel level, float smoke, float temp, const char* msg);
};

#endif // ALERT_MANAGER_H
