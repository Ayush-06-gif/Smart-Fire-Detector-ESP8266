/*
 * ============================================================
 *  Web Dashboard — Implementation
 * ============================================================
 */

#include "web_dashboard.h"

// Global reference needed for WebSocket callback
static WebDashboard* _instance = nullptr;

WebDashboard::WebDashboard()
    : _server(nullptr), _ws(nullptr), _alertMgr(nullptr), _lastPush(0)
{
    _instance = this;
}

void WebDashboard::begin(AlertManager* alertMgr) {
    _alertMgr = alertMgr;
    
    // Initialize LittleFS
    if (!LittleFS.begin()) {
        Serial.println(F("[WEB] LittleFS mount failed! Formatting..."));
        LittleFS.format();
        if (!LittleFS.begin()) {
            Serial.println(F("[WEB] LittleFS format failed. Dashboard unavailable."));
            return;
        }
    }
    Serial.println(F("[WEB] LittleFS mounted successfully"));
    
    // Create server and WebSocket
    _server = new AsyncWebServer(WEB_SERVER_PORT);
    _ws = new AsyncWebSocket(WEBSOCKET_PATH);
    
    // Setup WebSocket event handler
    _setupWebSocket();
    
    // Setup HTTP routes
    _setupRoutes();
    
    // Start server
    _server->begin();
    
    Serial.println(F("[WEB] Web server started"));
    Serial.print(F("[WEB] Dashboard: http://"));
    Serial.println(WiFi.localIP().toString());
}

void WebDashboard::_setupWebSocket() {
    _ws->onEvent([](AsyncWebSocket *server, AsyncWebSocketClient *client,
                    AwsEventType type, void *arg, uint8_t *data, size_t len) {
        if (_instance) {
            _instance->_onWsEvent(server, client, type, arg, data, len);
        }
    });
    _server->addHandler(_ws);
}

void WebDashboard::_onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                               AwsEventType type, void *arg, uint8_t *data, size_t len) {
    switch (type) {
        case WS_EVT_CONNECT:
            Serial.printf("[WEB] WebSocket client #%u connected from %s\n", 
                          client->id(), client->remoteIP().toString().c_str());
            break;
        case WS_EVT_DISCONNECT:
            Serial.printf("[WEB] WebSocket client #%u disconnected\n", client->id());
            break;
        case WS_EVT_DATA: {
            // Handle incoming commands from dashboard
            AwsFrameInfo *info = (AwsFrameInfo*)arg;
            if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
                data[len] = 0; // null terminate
                String cmd = (char*)data;
                Serial.print(F("[WEB] WS command: "));
                Serial.println(cmd);
            }
            break;
        }
        case WS_EVT_PONG:
        case WS_EVT_ERROR:
            break;
    }
}

void WebDashboard::_setupRoutes() {
    // Serve static files from LittleFS
    _server->serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
    
    // API: Get current status as JSON
    _server->on("/api/status", HTTP_GET, [this](AsyncWebServerRequest *request) {
        // Build a minimal status response
        StaticJsonDocument<512> doc;
        doc["firmware"] = FIRMWARE_VERSION;
        doc["uptime"]   = millis() / 1000;
        doc["heap"]     = ESP.getFreeHeap();
        doc["clients"]  = _ws->count();
        doc["ip"]       = WiFi.localIP().toString();
        doc["hostname"] = MDNS_HOSTNAME;
        
        String json;
        serializeJson(doc, json);
        request->send(200, "application/json", json);
    });
    
    // API: Reset alarm
    _server->on("/api/reset", HTTP_POST, [this](AsyncWebServerRequest *request) {
        if (_alertMgr) {
            _alertMgr->silenceAlarm();
        }
        request->send(200, "application/json", "{\"status\":\"ok\",\"action\":\"alarm_silenced\"}");
        Serial.println(F("[WEB] Alarm reset via dashboard"));
    });
    
    // API: Test alarm
    _server->on("/api/test-alarm", HTTP_POST, [this](AsyncWebServerRequest *request) {
        if (_alertMgr) {
            _alertMgr->triggerTestAlarm();
        }
        request->send(200, "application/json", "{\"status\":\"ok\",\"action\":\"test_alarm_triggered\"}");
        Serial.println(F("[WEB] Test alarm triggered via dashboard"));
    });
    
    // API: Get alert log
    _server->on("/api/alerts", HTTP_GET, [this](AsyncWebServerRequest *request) {
        StaticJsonDocument<2048> doc;
        JsonArray alerts = doc.createNestedArray("alerts");
        
        if (_alertMgr) {
            int count = _alertMgr->getAlertCount();
            // Return last 20 alerts max
            int start = count > 20 ? count - 20 : 0;
            for (int i = start; i < count; i++) {
                AlertLogEntry entry = _alertMgr->getAlert(i);
                JsonObject alert = alerts.createNestedObject();
                alert["time"]    = entry.timestamp / 1000;
                alert["level"]   = PredictionEngine::riskLevelToString(entry.level);
                alert["smoke"]   = entry.smoke;
                alert["temp"]    = entry.temperature;
                alert["message"] = entry.message;
            }
        }
        
        String json;
        serializeJson(doc, json);
        request->send(200, "application/json", json);
    });
    
    // API: Clear alerts
    _server->on("/api/alerts/clear", HTTP_POST, [this](AsyncWebServerRequest *request) {
        if (_alertMgr) {
            _alertMgr->clearAlerts();
        }
        request->send(200, "application/json", "{\"status\":\"ok\",\"action\":\"alerts_cleared\"}");
    });
    
    // 404 handler
    _server->onNotFound([](AsyncWebServerRequest *request) {
        request->send(404, "text/plain", "Not Found");
    });
}

void WebDashboard::pushSensorData(const SensorData &data, 
                                   const RiskAssessment &assessment) {
    if (!_ws || _ws->count() == 0) return;
    
    String payload = _buildJsonPayload(data, assessment);
    _ws->textAll(payload);
}

String WebDashboard::_buildJsonPayload(const SensorData &sData, 
                                        const RiskAssessment &assessment) {
    StaticJsonDocument<512> doc;
    
    doc["smoke"]       = round(sData.smokeSmoothed);
    doc["smokeRaw"]    = round(sData.smokeRaw);
    doc["temperature"] = round(sData.temperature * 10.0f) / 10.0f;
    doc["humidity"]    = round(sData.humidity);
    doc["smokeRoC"]    = round(sData.smokeRateOfChange * 10.0f) / 10.0f;
    doc["tempRoC"]     = round(sData.tempRateOfChange * 100.0f) / 100.0f;
    
    doc["riskLevel"]   = PredictionEngine::riskLevelToString(assessment.level);
    doc["riskScore"]   = assessment.totalScore;
    doc["description"] = assessment.description;
    
    // Score breakdown
    JsonObject scores  = doc.createNestedObject("scores");
    scores["smoke"]    = assessment.smokeScore;
    scores["temp"]     = assessment.tempScore;
    scores["smokeRoC"] = assessment.smokeRoCScore;
    scores["tempRoC"]  = assessment.tempRoCScore;
    scores["combined"] = assessment.combinedBonus;
    
    doc["uptime"]      = millis() / 1000;
    doc["heap"]        = ESP.getFreeHeap();
    doc["clients"]     = _ws->count();
    
    String json;
    serializeJson(doc, json);
    return json;
}

void WebDashboard::update() {
    if (_ws) {
        _ws->cleanupClients();
    }
}

int WebDashboard::getClientCount() {
    return _ws ? _ws->count() : 0;
}
