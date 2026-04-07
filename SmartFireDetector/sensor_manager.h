/*
 * ============================================================
 *  Sensor Manager — Header
 * ============================================================
 *  Reads MQ-2 (smoke) and DHT11 (temperature/humidity),
 *  applies exponential moving average smoothing,
 *  and calculates rate of change for prediction.
 * ============================================================
 */

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include <DHT.h>
#include "config.h"

struct SensorData {
    float smokeRaw;          // Raw ADC value (0–1024)
    float smokeSmoothed;     // EMA smoothed smoke
    float temperature;       // °C (smoothed)
    float humidity;          // % (smoothed)
    float smokeRateOfChange; // Δsmoke/second
    float tempRateOfChange;  // Δtemp/second
    bool  sensorReady;       // True after warm-up
    unsigned long timestamp; // millis() at reading
};

class SensorManager {
public:
    SensorManager();
    void begin();
    bool update();           // Returns true if new data available
    SensorData getData();

    float getSmokeLevel();
    float getTemperature();
    float getHumidity();
    float getSmokeRoC();
    float getTempRoC();
    bool  isReady();

private:
    DHT _dht;
    SensorData _data;

    // Exponential Moving Average state
    float _smokeEMA;
    float _tempEMA;
    float _humEMA;
    bool  _emaInitialized;

    // Rate of change tracking
    static const int ROC_BUFFER_SIZE = 10;
    float    _smokeHistory[ROC_BUFFER_SIZE];
    float    _tempHistory[ROC_BUFFER_SIZE];
    unsigned long _timeHistory[ROC_BUFFER_SIZE];
    int      _historyIndex;
    int      _historyCount;

    // Timing
    unsigned long _lastReadTime;
    unsigned long _warmupStart;
    bool _warmedUp;

    // EMA smoothing factor (0–1, lower = more smoothing)
    static constexpr float EMA_ALPHA = 2.0f / (SMOOTHING_WINDOW + 1);

    void _updateEMA(float rawSmoke, float rawTemp, float rawHum);
    void _updateRateOfChange();
    void _pushHistory(float smoke, float temp);
};

#endif // SENSOR_MANAGER_H
