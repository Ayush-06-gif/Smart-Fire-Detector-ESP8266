/*
 * ============================================================
 *  Sensor Manager — Implementation
 * ============================================================
 */

#include "sensor_manager.h"

SensorManager::SensorManager()
    : _dht(PIN_DHT, DHT_TYPE),
      _smokeEMA(0), _tempEMA(0), _humEMA(0),
      _emaInitialized(false),
      _historyIndex(0), _historyCount(0),
      _lastReadTime(0), _warmupStart(0), _warmedUp(false)
{
    memset(&_data, 0, sizeof(_data));
    memset(_smokeHistory, 0, sizeof(_smokeHistory));
    memset(_tempHistory, 0, sizeof(_tempHistory));
    memset(_timeHistory, 0, sizeof(_timeHistory));
}

void SensorManager::begin() {
    pinMode(PIN_MQ2, INPUT);
    _dht.begin();
    _warmupStart = millis();
    _warmedUp = false;
    _data.sensorReady = false;

    Serial.println(F("[SENSOR] Initializing sensors..."));
    Serial.print(F("[SENSOR] MQ-2 warm-up: "));
    Serial.print(MQ2_WARMUP_MS / 1000);
    Serial.println(F(" seconds"));
}

bool SensorManager::update() {
    unsigned long now = millis();

    // Check warm-up period
    if (!_warmedUp) {
        if (now - _warmupStart < MQ2_WARMUP_MS) {
            return false; // Still warming up
        }
        _warmedUp = true;
        _data.sensorReady = true;
        Serial.println(F("[SENSOR] MQ-2 warm-up complete. Sensors ready."));
    }

    // Respect read interval
    if (now - _lastReadTime < SENSOR_READ_INTERVAL) {
        return false;
    }
    _lastReadTime = now;

    // ── Read raw sensor values ──
    int rawSmokeADC = analogRead(PIN_MQ2);
    float rawSmoke = (float)rawSmokeADC;

    float rawTemp = _dht.readTemperature();
    float rawHum  = _dht.readHumidity();

    // Validate DHT readings
    if (isnan(rawTemp) || isnan(rawHum)) {
        Serial.println(F("[SENSOR] DHT read error — using last known values"));
        rawTemp = _tempEMA;
        rawHum  = _humEMA;
    }

    // ── Apply smoothing ──
    _updateEMA(rawSmoke, rawTemp, rawHum);

    // ── Track history for rate of change ──
    _pushHistory(_smokeEMA, _tempEMA);
    _updateRateOfChange();

    // ── Populate data struct ──
    _data.smokeRaw          = rawSmoke;
    _data.smokeSmoothed     = _smokeEMA;
    _data.temperature       = _tempEMA;
    _data.humidity          = _humEMA;
    _data.timestamp         = now;

    return true; // New data available
}

void SensorManager::_updateEMA(float rawSmoke, float rawTemp, float rawHum) {
    if (!_emaInitialized) {
        // Seed EMA with first reading
        _smokeEMA = rawSmoke;
        _tempEMA  = rawTemp;
        _humEMA   = rawHum;
        _emaInitialized = true;
    } else {
        // Exponential Moving Average: EMA = α * raw + (1-α) * prevEMA
        _smokeEMA = EMA_ALPHA * rawSmoke + (1.0f - EMA_ALPHA) * _smokeEMA;
        _tempEMA  = EMA_ALPHA * rawTemp  + (1.0f - EMA_ALPHA) * _tempEMA;
        _humEMA   = EMA_ALPHA * rawHum   + (1.0f - EMA_ALPHA) * _humEMA;
    }
}

void SensorManager::_pushHistory(float smoke, float temp) {
    _smokeHistory[_historyIndex] = smoke;
    _tempHistory[_historyIndex]  = temp;
    _timeHistory[_historyIndex]  = millis();
    _historyIndex = (_historyIndex + 1) % ROC_BUFFER_SIZE;
    if (_historyCount < ROC_BUFFER_SIZE) _historyCount++;
}

void SensorManager::_updateRateOfChange() {
    if (_historyCount < 2) {
        _data.smokeRateOfChange = 0;
        _data.tempRateOfChange  = 0;
        return;
    }

    // Find the oldest sample within ROC_WINDOW_MS
    unsigned long now = millis();
    int oldestIdx = -1;
    unsigned long oldestTime = now;

    for (int i = 0; i < _historyCount; i++) {
        int idx = (_historyIndex - _historyCount + i + ROC_BUFFER_SIZE) % ROC_BUFFER_SIZE;
        if (now - _timeHistory[idx] <= ROC_WINDOW_MS && _timeHistory[idx] < oldestTime) {
            oldestTime = _timeHistory[idx];
            oldestIdx = idx;
        }
    }

    if (oldestIdx < 0 || oldestTime == now) {
        _data.smokeRateOfChange = 0;
        _data.tempRateOfChange  = 0;
        return;
    }

    // Latest reading index
    int latestIdx = (_historyIndex - 1 + ROC_BUFFER_SIZE) % ROC_BUFFER_SIZE;
    float dt = (float)(now - oldestTime) / 1000.0f; // seconds

    if (dt < 0.1f) {
        _data.smokeRateOfChange = 0;
        _data.tempRateOfChange  = 0;
        return;
    }

    _data.smokeRateOfChange = (_smokeHistory[latestIdx] - _smokeHistory[oldestIdx]) / dt;
    _data.tempRateOfChange  = (_tempHistory[latestIdx]  - _tempHistory[oldestIdx])  / dt;
}

// ── Getters ──

SensorData SensorManager::getData() {
    return _data;
}

float SensorManager::getSmokeLevel() {
    return _data.smokeSmoothed;
}

float SensorManager::getTemperature() {
    return _data.temperature;
}

float SensorManager::getHumidity() {
    return _data.humidity;
}

float SensorManager::getSmokeRoC() {
    return _data.smokeRateOfChange;
}

float SensorManager::getTempRoC() {
    return _data.tempRateOfChange;
}

bool SensorManager::isReady() {
    return _data.sensorReady;
}
