/*
 * ============================================================
 *  Prediction Engine — Implementation
 * ============================================================
 *  Scoring breakdown:
 *    Smoke Level:  0 (normal) / +2 (warning) / +4 (danger/critical)
 *    Temperature:  0 (normal) / +2 (warning) / +4 (danger/critical)
 *    Smoke RoC:    0 (stable) / +1 (moderate) / +3 (rapid)
 *    Temp RoC:     0 (stable) / +1 (moderate) / +3 (rapid)
 *    Combined:     +2 bonus if BOTH smoke and temp are elevated
 *
 *  Total 0–2 = SAFE, 3–5 = WARNING, 6–8 = DANGER, 9+ = CRITICAL
 * ============================================================
 */

#include "prediction_engine.h"

PredictionEngine::PredictionEngine()
    : _lastLevel(RISK_SAFE), _lastScore(0)
{}

RiskAssessment PredictionEngine::evaluate(float smokeLevel, float temperature,
                                           float smokeRoC, float tempRoC)
{
    RiskAssessment assessment;
    
    // Score each factor
    assessment.smokeScore    = _scoreSmokeLevel(smokeLevel);
    assessment.tempScore     = _scoreTemperature(temperature);
    assessment.smokeRoCScore = _scoreSmokeRoC(smokeRoC);
    assessment.tempRoCScore  = _scoreTempRoC(tempRoC);
    assessment.combinedBonus = _scoreCombined(smokeLevel, temperature);
    
    // Total score
    assessment.totalScore = assessment.smokeScore
                          + assessment.tempScore
                          + assessment.smokeRoCScore
                          + assessment.tempRoCScore
                          + assessment.combinedBonus;
    
    // Map to risk level
    assessment.level = _scoreToLevel(assessment.totalScore);
    
    // Build human-readable description
    _buildDescription(assessment);
    
    // Cache last result
    _lastLevel = assessment.level;
    _lastScore = assessment.totalScore;
    
    return assessment;
}

int PredictionEngine::_scoreSmokeLevel(float smoke) {
    if (smoke >= SMOKE_DANGER)    return 4;
    if (smoke >= SMOKE_WARNING)   return 2;
    return 0;
}

int PredictionEngine::_scoreTemperature(float temp) {
    if (temp >= TEMP_DANGER)      return 4;
    if (temp >= TEMP_WARNING)     return 2;
    return 0;
}

int PredictionEngine::_scoreSmokeRoC(float roc) {
    if (roc >= SMOKE_ROC_DANGER)  return 3;
    if (roc >= SMOKE_ROC_WARNING) return 1;
    return 0;
}

int PredictionEngine::_scoreTempRoC(float roc) {
    if (roc >= TEMP_ROC_DANGER)   return 3;
    if (roc >= TEMP_ROC_WARNING)  return 1;
    return 0;
}

int PredictionEngine::_scoreCombined(float smoke, float temp) {
    // Bonus if BOTH smoke and temp are elevated — strong fire indicator
    if (smoke >= SMOKE_WARNING && temp >= TEMP_WARNING) {
        return 2;
    }
    return 0;
}

RiskLevel PredictionEngine::_scoreToLevel(int score) {
    if (score >= RISK_SCORE_CRITICAL) return RISK_CRITICAL;
    if (score >= RISK_SCORE_DANGER)   return RISK_DANGER;
    if (score >= RISK_SCORE_WARNING)  return RISK_WARNING;
    return RISK_SAFE;
}

void PredictionEngine::_buildDescription(RiskAssessment &assessment) {
    switch (assessment.level) {
        case RISK_SAFE:
            strncpy_P(assessment.description, PSTR("All clear — no threats detected"), 63);
            break;
        case RISK_WARNING:
            strncpy_P(assessment.description, PSTR("Caution — elevated readings detected"), 63);
            break;
        case RISK_DANGER:
            strncpy_P(assessment.description, PSTR("DANGER — high fire risk detected!"), 63);
            break;
        case RISK_CRITICAL:
            strncpy_P(assessment.description, PSTR("CRITICAL — immediate fire threat!"), 63);
            break;
    }
    assessment.description[63] = '\0';
}

RiskLevel PredictionEngine::getLastRiskLevel() {
    return _lastLevel;
}

int PredictionEngine::getLastScore() {
    return _lastScore;
}

const char* PredictionEngine::riskLevelToString(RiskLevel level) {
    switch (level) {
        case RISK_SAFE:     return "SAFE";
        case RISK_WARNING:  return "WARNING";
        case RISK_DANGER:   return "DANGER";
        case RISK_CRITICAL: return "CRITICAL";
        default:            return "UNKNOWN";
    }
}

const char* PredictionEngine::riskLevelToEmoji(RiskLevel level) {
    switch (level) {
        case RISK_SAFE:     return "✅";
        case RISK_WARNING:  return "⚠️";
        case RISK_DANGER:   return "🔥";
        case RISK_CRITICAL: return "🚨";
        default:            return "❓";
    }
}
