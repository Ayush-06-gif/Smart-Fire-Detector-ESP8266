/*
 * ============================================================
 *  Prediction Engine — Header
 * ============================================================
 *  Multi-factor fire risk scoring system.
 *  Evaluates smoke level, temperature, and their rates of
 *  change to produce a risk level: SAFE → WARNING → DANGER → CRITICAL
 * ============================================================
 */

#ifndef PREDICTION_ENGINE_H
#define PREDICTION_ENGINE_H

#include <Arduino.h>
#include "config.h"

// Risk levels
enum RiskLevel {
    RISK_SAFE     = 0,
    RISK_WARNING  = 1,
    RISK_DANGER   = 2,
    RISK_CRITICAL = 3
};

// Detailed breakdown of what contributed to the score
struct RiskAssessment {
    RiskLevel level;
    int       totalScore;
    int       smokeScore;
    int       tempScore;
    int       smokeRoCScore;
    int       tempRoCScore;
    int       combinedBonus;
    char      description[64];
};

class PredictionEngine {
public:
    PredictionEngine();
    
    RiskAssessment evaluate(float smokeLevel, float temperature,
                            float smokeRoC, float tempRoC);
    
    RiskLevel getLastRiskLevel();
    int       getLastScore();
    
    static const char* riskLevelToString(RiskLevel level);
    static const char* riskLevelToEmoji(RiskLevel level);

private:
    RiskLevel _lastLevel;
    int       _lastScore;
    
    int _scoreSmokeLevel(float smoke);
    int _scoreTemperature(float temp);
    int _scoreSmokeRoC(float roc);
    int _scoreTempRoC(float roc);
    int _scoreCombined(float smoke, float temp);
    RiskLevel _scoreToLevel(int score);
    void _buildDescription(RiskAssessment &assessment);
};

#endif // PREDICTION_ENGINE_H
