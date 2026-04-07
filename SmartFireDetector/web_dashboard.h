/*
 * ============================================================
 *  Web Dashboard — Header
 * ============================================================
 *  Async web server serving the dashboard from LittleFS,
 *  with WebSocket for real-time data push and REST API
 *  endpoints for control.
 * ============================================================
 */

#ifndef WEB_DASHBOARD_H
#define WEB_DASHBOARD_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPAsyncTCP.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensor_manager.h"
#include "prediction_engine.h"
#include "alert_manager.h"

class WebDashboard {
public:
    WebDashboard();
    void begin(AlertManager* alertMgr);
    void pushSensorData(const SensorData &data, const RiskAssessment &assessment);
    void update(); // Call in loop for WebSocket cleanup
    
    int getClientCount();

private:
    AsyncWebServer* _server;
    AsyncWebSocket* _ws;
    AlertManager*   _alertMgr;
    
    unsigned long _lastPush;
    
    void _setupRoutes();
    void _setupWebSocket();
    void _onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                    AwsEventType type, void *arg, uint8_t *data, size_t len);
    
    String _buildJsonPayload(const SensorData &sData, const RiskAssessment &assessment);
};

#endif // WEB_DASHBOARD_H
